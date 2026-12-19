#include "Controler.h"
#include "Playe.h"
#include "Camera/CameraComponent.h"
#include "MotionControllerComponent.h"
#include "SpeedModifierComponent.h"
#include "GameFramework/PlayerController.h"

UControler::UControler()
{
	//Update every frame
	PrimaryComponentTick.bCanEverTick = true;

	//Right Joystick for horizontal movement
	MoveXKey = FKey(TEXT("OculusTouch_Right_Thumbstick_X"));

	//Right Joystick for vertical movement
	MoveYKey = FKey(TEXT("OculusTouch_Right_Thumbstick_Y"));

	//Left Joystick for horizontal rotation
	TurnXKey = FKey(TEXT("OculusTouch_Left_Thumbstick_X"));

	//Right Trrigger for interaction
	InteractKey = FKey(TEXT("OculusTouch_Right_Trigger_Axis"));

	//Right Joystick button for jump
	JumpKey = FKey(TEXT("OculusTouch_Right_Thumbstick"));
}

void UControler::BeginPlay()
{
	Super::BeginPlay();

	//Get the player reference and camera component
	PlayerRef = Cast<APlaye>(GetOwner());
	Camera = GetOwner()->FindComponentByClass<UCameraComponent>();

	//Get the motion controller components
	TArray<UMotionControllerComponent*> Controllers;
	GetOwner()->GetComponents(Controllers);
	for (UMotionControllerComponent* C : Controllers)
	{
		if (C->MotionSource == FName("LeftAim"))  LeftController = C;
		if (C->MotionSource == FName("RightAim")) RightController = C;
	}

	if (!Camera)          UE_LOG(LogTemp, Warning, TEXT("Camera not found"));
	if (!RightController) UE_LOG(LogTemp, Warning, TEXT("RightAim not found"));
	if (!LeftController)  UE_LOG(LogTemp, Warning, TEXT("LeftAim not found"));
}

//Get the player controller from the player reference
APlayerController* UControler::GetPC() const
{
	return PlayerRef ? Cast<APlayerController>(PlayerRef->GetController()) : nullptr;
}

void UControler::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!PlayerRef || !PlayerRef->IsAlive) return;

	MovePlayer(DeltaTime);
	RotateView(DeltaTime);
	CheckInteraction();

	if (APlayerController* PC = GetPC())
	{
		const bool bPressed = PC->GetInputAnalogKeyState(InteractKey) > 0.5f;
		if (bPressed && !bTriggerWasPressed) HandleInteraction();
		bTriggerWasPressed = bPressed;

		const bool bJumpPressed = PC->IsInputKeyDown(JumpKey);
		if (bJumpPressed && !bJumpWasPressed) Jump();
		bJumpWasPressed = bJumpPressed;
	}

	//Gravity is always applied, not only while jumping
	UpdateJump(DeltaTime);
}

// Right Joystick 
void UControler::MovePlayer(float DeltaTime)
{
	APlayerController* PC = GetPC();
	if (!PC || !Camera) return;

	//Horizontal an vertical values from right joystick
	float X = PC->GetInputAnalogKeyState(MoveXKey);
	float Y = PC->GetInputAnalogKeyState(MoveYKey);

	//Ignore small values to avoid drift
	if (FMath::Abs(X) < Deadzone) X = 0.f;
	if (FMath::Abs(Y) < Deadzone) Y = 0.f;
	if (X == 0.f && Y == 0.f) return;

	//Get the forward and right vectors of the camera
	FVector Forward = Camera->GetForwardVector();
	FVector Right = Camera->GetRightVector();
	Forward.Z = 0.f; Right.Z = 0.f;
	Forward.Normalize(); Right.Normalize();

	//SpeedModifier component to modify the movement speed
	const float Mult = PlayerRef->SpeedModifier ? PlayerRef->SpeedModifier->SpeedMultiplier : 1.f;
	FHitResult Hit;
	PlayerRef->AddActorWorldOffset(
		(Forward * Y + Right * X) * MoveSpeed * Mult * DeltaTime,
		true, &Hit);
}

//Left Joystick
void UControler::RotateView(float DeltaTime)
{
	APlayerController* PC = GetPC();
	if (!PC || !Camera) return;

	const float X = PC->GetInputAnalogKeyState(TurnXKey);
	if (FMath::Abs(X) < Deadzone) return;

	const FVector Before = Camera->GetComponentLocation();
	PlayerRef->AddActorWorldRotation(FRotator(0.f, X * TurnSpeed * DeltaTime, 0.f));
	PlayerRef->AddActorWorldOffset(Before - Camera->GetComponentLocation(), true);
}

//Check interaction 
void UControler::CheckInteraction()
{
	if (!RightController) return;

	const FVector Start = RightController->GetComponentLocation();
	const FVector End = Start + RightController->GetForwardVector() * InteractionDistance;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(PlayerRef);

	HitActor = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params)
		? Hit.GetActor() : nullptr;
}

//Handle interaction with the hit actor 
void UControler::HandleInteraction()
{
	if (!HitActor) return;
	UE_LOG(LogTemp, Log, TEXT("Interacting with: %s"), *HitActor->GetName());
}

//Check if there is something solid right below the player
bool UControler::IsGrounded() const
{
	if (!PlayerRef) return false;

	//Use the actor bounds (colliding components only) to know where the feet are
	FVector Origin, Extent;
	PlayerRef->GetActorBounds(true, Origin, Extent);

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(PlayerRef);

	//Trace from the center of the player down to the feet plus a small margin
	const FVector Start = Origin;
	const FVector End = Start - FVector(0.f, 0.f, Extent.Z + GroundCheckDistance);

	return GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
}

//Initiate jump
void UControler::Jump()
{
	//Only jump if the player is standing on something
	if (!PlayerRef || bIsJumping || !IsGrounded()) return;

	bIsJumping = true;
	VerticalVelocity = JumpForce;
}

//Vertical movement update (gravity is always active) and check for landing
void UControler::UpdateJump(float DeltaTime)
{
	if (!PlayerRef) return;

	//Gravity always applies, so the player also falls when walking off an object
	VerticalVelocity -= Gravity * DeltaTime;

	FHitResult Hit;
	PlayerRef->AddActorWorldOffset(FVector(0.f, 0.f, VerticalVelocity * DeltaTime), true, &Hit);

	if (Hit.bBlockingHit)
	{
		//Hit while falling = landed
		if (VerticalVelocity < 0.f)
		{
			bIsJumping = false;
		}

		//Hit while going up = ceiling, or landed: stop vertical movement
		VerticalVelocity = 0.f;
	}
}