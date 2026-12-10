#include "Controler.h"
#include "Playe.h"
#include "Camera/CameraComponent.h"
#include "MotionControllerComponent.h"
#include "SpeedModifierComponent.h"
#include "BusDriveControlComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "GameFramework/Actor.h"
#include "EngineUtils.h"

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

	//Left trigger for the left VR hand
	LeftInteractKey = FKey(TEXT("OculusTouch_Left_Trigger_Axis"));

	//Clicking the left thumbstick exits the driver's seat
	ExitDriveKey = FKey(TEXT("OculusTouch_Left_Thumbstick"));

	//Keyboard A supports editor/desktop iteration; the right controller A face button toggles the VR seat.
	DriverSeatToggleKey = FKey(TEXT("A"));
	DriverSeatToggleVRKey = FKey(TEXT("OculusTouch_Right_FaceButton1"));

	//Right Joystick button for jump
	JumpKey = FKey(TEXT("OculusTouch_Right_Thumbstick"));
}

void UControler::BeginPlay()
{
	Super::BeginPlay();

	//Get the player reference and camera component
	PlayerRef = Cast<APlaye>(GetOwner());
	Camera = GetOwner()->FindComponentByClass<UCameraComponent>();
	TryBindEnhancedHandActions();

	// Prefer aim poses for the hand rays, then fall back to the grip poses used by BP_Player.
	TArray<UMotionControllerComponent*> Controllers;
	GetOwner()->GetComponents(Controllers);
	UMotionControllerComponent* LeftGripFallback = nullptr;
	UMotionControllerComponent* RightGripFallback = nullptr;
	for (UMotionControllerComponent* C : Controllers)
	{
		if (!C)
		{
			continue;
		}

		const FString Source = C->MotionSource.ToString();
		const FString ComponentName = C->GetName();
		if (Source.Equals(TEXT("LeftAim"), ESearchCase::IgnoreCase))
		{
			LeftController = C;
		}
		else if (Source.Equals(TEXT("RightAim"), ESearchCase::IgnoreCase))
		{
			RightController = C;
		}
		else if (ComponentName.Contains(TEXT("LeftGrip"), ESearchCase::IgnoreCase))
		{
			LeftGripFallback = C;
		}
		else if (ComponentName.Contains(TEXT("RightGrip"), ESearchCase::IgnoreCase))
		{
			RightGripFallback = C;
		}
	}

	if (!LeftController) LeftController = LeftGripFallback;
	if (!RightController) RightController = RightGripFallback;

	if (!Camera)          UE_LOG(LogTemp, Warning, TEXT("Camera not found"));
	if (!RightController) UE_LOG(LogTemp, Warning, TEXT("RightAim not found"));
	if (!LeftController)  UE_LOG(LogTemp, Warning, TEXT("LeftAim not found"));
}

void UControler::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ExitDriveMode();
	Super::EndPlay(EndPlayReason);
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

	if (APlayerController* PC = GetPC())
	{
		TryBindEnhancedHandActions();

		const bool bExitPressed = PC->IsInputKeyDown(ExitDriveKey);
		if (bExitPressed && !bExitDriveWasPressed)
		{
			ExitDriveMode();
		}
		bExitDriveWasPressed = bExitPressed;

		const bool bSeatTogglePressed = PC->IsInputKeyDown(DriverSeatToggleKey) ||
			PC->IsInputKeyDown(DriverSeatToggleVRKey);
		if (bSeatTogglePressed && !bDriverSeatToggleWasPressed)
		{
			ToggleDriverSeatMode();
		}
		bDriverSeatToggleWasPressed = bSeatTogglePressed;

		UpdateHandControl(LeftController, LeftInteractKey, true, bLeftTriggerWasPressed, LeftActiveBusControl);
		UpdateHandControl(RightController, InteractKey, false, bTriggerWasPressed, RightActiveBusControl);

		const bool bJumpPressed = PC->IsInputKeyDown(JumpKey);
		if (bJumpPressed && !bJumpWasPressed) Jump();
		bJumpWasPressed = bJumpPressed;
	}

	UpdateJump(DeltaTime);
}

void UControler::ToggleDriverSeatMode()
{
	if (!PlayerRef)
	{
		return;
	}

	if (PlayerRef->IsDrivingBus())
	{
		ExitDriveMode();
		return;
	}

	AActor* Bus = nullptr;
	FTransform SeatView = FTransform::Identity;
	FTransform ExitView = FTransform::Identity;
	if (!FindNearbyDriverBus(Bus, SeatView, ExitView))
	{
		return;
	}

	UBusDriveControlComponent* BusControl = Bus->FindComponentByClass<UBusDriveControlComponent>();
	if (!BusControl)
	{
		BusControl = Cast<UBusDriveControlComponent>(Bus->AddComponentByClass(
			UBusDriveControlComponent::StaticClass(), false, FTransform::Identity, false));
	}

	if (BusControl && PlayerRef->EnterBusSeatMode(Bus, SeatView, ExitView))
	{
		DrivenBusControl = BusControl;
		UE_LOG(LogTemp, Log, TEXT("Entered driver seat on %s."), *Bus->GetName());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Could not enter the driver seat. Check BP_Player camera and bus controls."));
	}
}

bool UControler::FindNearbyDriverBus(AActor*& OutBus, FTransform& OutSeatView,
	FTransform& OutExitView) const
{
	OutBus = nullptr;
	if (!GetWorld() || !PlayerRef || !Camera)
	{
		return false;
	}

	float BestDistanceSquared = FMath::Square(DriverEntryRadius);
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Candidate = *It;
		if (!IsValid(Candidate) || Candidate == PlayerRef)
		{
			continue;
		}

		TArray<UStaticMeshComponent*> Meshes;
		Candidate->GetComponents(Meshes);
		UStaticMeshComponent* ForwardButton = nullptr;
		UStaticMeshComponent* ReverseButton = nullptr;
		UStaticMeshComponent* NeutralButton = nullptr;
		UStaticMeshComponent* SteeringWheel = nullptr;
		for (UStaticMeshComponent* Mesh : Meshes)
		{
			if (!IsValid(Mesh)) continue;
			const FName Name = Mesh->GetFName();
			if (Name == FName(TEXT("Btn_DriveUp"))) ForwardButton = Mesh;
			else if (Name == FName(TEXT("Btn_DriveDown"))) ReverseButton = Mesh;
			else if (Name == FName(TEXT("Btn_DriveNeutral"))) NeutralButton = Mesh;
			else if (Name == FName(TEXT("Steering_Wheel"))) SteeringWheel = Mesh;
		}

		// Only offer the seat toggle on bus actors that carry the complete old-bus physical control set.
		if (!ForwardButton || !ReverseButton || !NeutralButton || !SteeringWheel)
		{
			continue;
		}

		FVector BoundsOrigin;
		FVector BoundsExtent;
		Candidate->GetActorBounds(false, BoundsOrigin, BoundsExtent);
		if (BoundsExtent.IsNearlyZero())
		{
			continue;
		}

		const FTransform BusTransform = Candidate->GetActorTransform();
		FBox LocalBounds(ForceInit);
		for (int32 XSign : {-1, 1})
		{
			for (int32 YSign : {-1, 1})
			{
				for (int32 ZSign : {-1, 1})
				{
					const FVector WorldCorner = BoundsOrigin + FVector(
						BoundsExtent.X * XSign, BoundsExtent.Y * YSign, BoundsExtent.Z * ZSign);
					LocalBounds += BusTransform.InverseTransformPosition(WorldCorner);
				}
			}
		}

		const FVector WheelLocal = BusTransform.InverseTransformPosition(SteeringWheel->GetComponentLocation());
		const float LocalCenterY = (LocalBounds.Min.Y + LocalBounds.Max.Y) * 0.5f;
		const float SideSign = WheelLocal.Y <= LocalCenterY ? -1.0f : 1.0f;
		const float DoorX = WheelLocal.X + DriverDoorForwardOffset;
		const float DoorY = (SideSign < 0.0f ? LocalBounds.Min.Y : LocalBounds.Max.Y) +
			SideSign * DriverDoorSideOffset;
		const FVector DoorLocal(DoorX, DoorY, LocalBounds.Min.Z + DriverDoorViewHeight);
		const FVector SeatLocal(WheelLocal.X - DriverSeatBackOffset, WheelLocal.Y,
			WheelLocal.Z + DriverSeatViewHeightOffset);
		const FVector DoorWorld = BusTransform.TransformPosition(DoorLocal);
		const FVector SeatWorld = BusTransform.TransformPosition(SeatLocal);
		const float DistanceSquared = FVector::DistSquared(Camera->GetComponentLocation(), DoorWorld);
		if (DistanceSquared > BestDistanceSquared)
		{
			continue;
		}

		FRotator ExitRotation = Candidate->GetActorRotation();
		ExitRotation.Yaw += SideSign * 90.0f;
		OutBus = Candidate;
		OutSeatView = FTransform(Candidate->GetActorRotation(), SeatWorld);
		OutExitView = FTransform(ExitRotation, DoorWorld);
		BestDistanceSquared = DistanceSquared;
	}

	return IsValid(OutBus);
}

// Right Joystick 
void UControler::MovePlayer(float DeltaTime)
{
	APlayerController* PC = GetPC();
	if (!PC || !Camera || (PlayerRef && PlayerRef->IsDrivingBus())) return;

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
	if (!PC || !Camera || (PlayerRef && PlayerRef->IsDrivingBus())) return;

	const float X = PC->GetInputAnalogKeyState(TurnXKey);
	if (FMath::Abs(X) < Deadzone) return;

	const FVector Before = Camera->GetComponentLocation();
	PlayerRef->AddActorWorldRotation(FRotator(0.f, X * TurnSpeed * DeltaTime, 0.f));
	PlayerRef->AddActorWorldOffset(Before - Camera->GetComponentLocation(), true);
}

void UControler::UpdateHandControl(UMotionControllerComponent* Hand, const FKey& TriggerKey,
	bool bLeftHand, bool& bWasPressed, TWeakObjectPtr<UBusDriveControlComponent>& ActiveBusControl)
{
	APlayerController* PC = GetPC();
	if (!PC || !Hand)
	{
		return;
	}

	const bool bPressed = PC->GetInputAnalogKeyState(TriggerKey) > 0.5f ||
		(bLeftHand ? bLeftGrabActionDown : bRightGrabActionDown);
	const int32 HandIndex = bLeftHand ? 0 : 1;

	if (bPressed && !bWasPressed)
	{
		const FVector Start = Hand->GetComponentLocation();
		const FVector End = Start + Hand->GetForwardVector() * InteractionDistance;
		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(PlayerRef);

		if (GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
		{
			AActor* HitActor = Hit.GetActor();
			UBusDriveControlComponent* BusControl = HitActor
				? HitActor->FindComponentByClass<UBusDriveControlComponent>()
				: nullptr;

			// BP_Bus_old is an Actor Blueprint, so keep its asset self-contained:
			// add the C++ controller to the streamed actor instance on first hand contact.
			// This avoids changing the bus parent class or any shared level/map asset.
			const FName HitComponentName = Hit.GetComponent()
				? Hit.GetComponent()->GetFName()
				: NAME_None;
			const bool bHitPhysicalDriveControl =
				HitComponentName == FName(TEXT("Btn_DriveUp")) ||
				HitComponentName == FName(TEXT("Btn_DriveDown")) ||
				HitComponentName == FName(TEXT("Btn_DriveNeutral")) ||
				HitComponentName == FName(TEXT("Steering_Wheel"));

			if (!BusControl && HitActor && bHitPhysicalDriveControl)
			{
				BusControl = Cast<UBusDriveControlComponent>(HitActor->AddComponentByClass(
					UBusDriveControlComponent::StaticClass(), false, FTransform::Identity, false));
			}

			if (BusControl && BusControl->BeginHandInteraction(Hand, Hit.GetComponent(), HandIndex))
			{
				if (PlayerRef->EnterBusDrivingMode(HitActor))
				{
					ActiveBusControl = BusControl;
					DrivenBusControl = BusControl;
				}
				else
				{
					BusControl->SelectNeutral();
					BusControl->EndHandInteraction(Hand, HandIndex);
				}
			}
			else if (HitActor)
			{
				UE_LOG(LogTemp, Log, TEXT("Interacting with: %s"), *HitActor->GetName());
			}
		}
	}

	if (bPressed && ActiveBusControl.IsValid())
	{
		ActiveBusControl->UpdateHandInteraction(Hand, HandIndex);
	}
	else if (!bPressed && bWasPressed && ActiveBusControl.IsValid())
	{
		ActiveBusControl->EndHandInteraction(Hand, HandIndex);
		ActiveBusControl.Reset();
	}

	bWasPressed = bPressed;
}

void UControler::TryBindEnhancedHandActions()
{
	APlayerController* PC = GetPC();
	UEnhancedInputComponent* EnhancedInput = PC
		? Cast<UEnhancedInputComponent>(PC->InputComponent)
		: nullptr;
	if (!EnhancedInput || BoundEnhancedInput.Get() == EnhancedInput)
	{
		return;
	}

	UInputAction* LeftPressed = LoadObject<UInputAction>(nullptr,
		TEXT("/Game/XRFramework/Input/Actions/IA_Grab_Left_Pressed.IA_Grab_Left_Pressed"));
	UInputAction* LeftReleased = LoadObject<UInputAction>(nullptr,
		TEXT("/Game/XRFramework/Input/Actions/IA_Grab_Left_Released.IA_Grab_Left_Released"));
	UInputAction* RightPressed = LoadObject<UInputAction>(nullptr,
		TEXT("/Game/XRFramework/Input/Actions/IA_Grab_Right_Pressed.IA_Grab_Right_Pressed"));
	UInputAction* RightReleased = LoadObject<UInputAction>(nullptr,
		TEXT("/Game/XRFramework/Input/Actions/IA_Grab_Right_Released.IA_Grab_Right_Released"));

	bool bBoundAnyAction = false;
	if (LeftPressed)
	{
		EnhancedInput->BindAction(LeftPressed, ETriggerEvent::Started, this, &UControler::OnLeftGrabPressed);
		EnhancedInput->BindAction(LeftPressed, ETriggerEvent::Completed, this, &UControler::OnLeftGrabReleased);
		EnhancedInput->BindAction(LeftPressed, ETriggerEvent::Canceled, this, &UControler::OnLeftGrabReleased);
		bBoundAnyAction = true;
	}
	if (LeftReleased)
	{
		EnhancedInput->BindAction(LeftReleased, ETriggerEvent::Started, this, &UControler::OnLeftGrabReleased);
		EnhancedInput->BindAction(LeftReleased, ETriggerEvent::Triggered, this, &UControler::OnLeftGrabReleased);
		bBoundAnyAction = true;
	}
	if (RightPressed)
	{
		EnhancedInput->BindAction(RightPressed, ETriggerEvent::Started, this, &UControler::OnRightGrabPressed);
		EnhancedInput->BindAction(RightPressed, ETriggerEvent::Completed, this, &UControler::OnRightGrabReleased);
		EnhancedInput->BindAction(RightPressed, ETriggerEvent::Canceled, this, &UControler::OnRightGrabReleased);
		bBoundAnyAction = true;
	}
	if (RightReleased)
	{
		EnhancedInput->BindAction(RightReleased, ETriggerEvent::Started, this, &UControler::OnRightGrabReleased);
		EnhancedInput->BindAction(RightReleased, ETriggerEvent::Triggered, this, &UControler::OnRightGrabReleased);
		bBoundAnyAction = true;
	}

	if (bBoundAnyAction)
	{
		BoundEnhancedInput = EnhancedInput;
		UE_LOG(LogTemp, Log, TEXT("VR bus controls bound to BP_Player Enhanced Input grab actions."));
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("VR bus controls could not load BP_Player grab Input Actions; using controller key fallback."));
	}
}

void UControler::OnLeftGrabPressed(const FInputActionValue& Value)
{
	bLeftGrabActionDown = true;
}

void UControler::OnLeftGrabReleased(const FInputActionValue& Value)
{
	bLeftGrabActionDown = false;
}

void UControler::OnRightGrabPressed(const FInputActionValue& Value)
{
	bRightGrabActionDown = true;
}

void UControler::OnRightGrabReleased(const FInputActionValue& Value)
{
	bRightGrabActionDown = false;
}

void UControler::ExitDriveMode()
{
	if (LeftActiveBusControl.IsValid() && LeftController)
	{
		LeftActiveBusControl->EndHandInteraction(LeftController, 0);
	}
	if (RightActiveBusControl.IsValid() && RightController)
	{
		RightActiveBusControl->EndHandInteraction(RightController, 1);
	}
	if (DrivenBusControl.IsValid())
	{
		DrivenBusControl->SelectNeutral();
	}

	LeftActiveBusControl.Reset();
	RightActiveBusControl.Reset();
	DrivenBusControl.Reset();
	if (PlayerRef)
	{
		PlayerRef->ExitBusDrivingMode();
	}
}

//Initiate jump
void UControler::Jump()
{
	if (!PlayerRef || bIsJumping) return;

	bIsJumping = true;
	GroundZ = PlayerRef->GetActorLocation().Z;
	VerticalVelocity = JumpForce;
}

//Jump movement upadte and check for landing
void UControler::UpdateJump(float DeltaTime)
{
	if (!PlayerRef || !bIsJumping) return;
	if (PlayerRef->IsDrivingBus())
	{
		bIsJumping = false;
		VerticalVelocity = 0.0f;
		return;
	}

	VerticalVelocity -= Gravity * DeltaTime;

	FHitResult Hit;
	PlayerRef->AddActorWorldOffset(FVector(0.f, 0.f, VerticalVelocity * DeltaTime), true, &Hit);

	if (Hit.bBlockingHit && VerticalVelocity > 0.f)
	{
		VerticalVelocity = 0.f;
	}

	const FVector Location = PlayerRef->GetActorLocation();
	if (Hit.bBlockingHit || Location.Z <= GroundZ)
	{
		PlayerRef->SetActorLocation(FVector(Location.X, Location.Y, FMath::Max(Location.Z, GroundZ)));
		bIsJumping = false;
		VerticalVelocity = 0.f;
	}
}
