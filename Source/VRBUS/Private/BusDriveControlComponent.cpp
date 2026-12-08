#include "BusDriveControlComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UBusDriveControlComponent::UBusDriveControlComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UBusDriveControlComponent::BeginPlay()
{
	Super::BeginPlay();
	FindAndConfigureControls();

	if (!ForwardButton.IsValid() || !ReverseButton.IsValid() || !NeutralButton.IsValid())
	{
		UE_LOG(LogTemp, Warning,
			TEXT("BusDriveControl on %s could not find every drive button. Check component names: %s, %s, %s."),
			*GetOwner()->GetName(), *ForwardButtonName.ToString(), *ReverseButtonName.ToString(), *NeutralButtonName.ToString());
	}

	if (!SteeringWheel.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("BusDriveControl on %s could not find wheel component '%s'."),
			*GetOwner()->GetName(), *SteeringWheelName.ToString());
	}
}

void UBusDriveControlComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!GetOwner() || DeltaTime <= 0.0f)
	{
		return;
	}

	MoveBus(DeltaTime);
}

bool UBusDriveControlComponent::BeginHandInteraction(USceneComponent* Hand,
	UPrimitiveComponent* HitComponent, int32 HandIndex)
{
	if (!IsValid(Hand) || !IsValid(HitComponent) || HandIndex < 0 || HandIndex > 1)
	{
		return false;
	}

	if (HandInteractions[HandIndex].Target.IsValid())
	{
		EndHandInteraction(HandInteractions[HandIndex].Hand.Get(), HandIndex);
	}

	if (HitComponent == SteeringWheel.Get())
	{
		if (SteeringHandIndex != INDEX_NONE && SteeringHandIndex != HandIndex)
		{
			return false;
		}

		SteeringHandIndex = HandIndex;
		HandInteractions[HandIndex].Hand = Hand;
		HandInteractions[HandIndex].Target = HitComponent;
		SteeringBaseRelativeTransform = SteeringWheel->GetRelativeTransform();
		SteeringGrabStartAngle = SteeringAngleDegrees;
		SteeringGrabAccumulatedAngle = 0.0f;
		PreviousWheelHandDirection = GetWheelHandDirection(Hand);
		return true;
	}

	UStaticMeshComponent* PressedButton = nullptr;
	if (HitComponent == ForwardButton.Get())
	{
		PressedButton = ForwardButton.Get();
		SelectedGear = EDriveGear::Forward;
	}
	else if (HitComponent == ReverseButton.Get())
	{
		PressedButton = ReverseButton.Get();
		SelectedGear = EDriveGear::Reverse;
	}
	else if (HitComponent == NeutralButton.Get())
	{
		PressedButton = NeutralButton.Get();
		SelectedGear = EDriveGear::Neutral;
	}

	if (!PressedButton)
	{
		return false;
	}

	HandInteractions[HandIndex].Hand = Hand;
	HandInteractions[HandIndex].Target = PressedButton;
	HandInteractions[HandIndex].OriginalRelativeLocation = PressedButton->GetRelativeLocation();
	PressedButton->SetRelativeLocation(
		HandInteractions[HandIndex].OriginalRelativeLocation +
		ButtonPressDirectionLocal.GetSafeNormal() * ButtonPressDistance);
	return true;
}

void UBusDriveControlComponent::UpdateHandInteraction(USceneComponent* Hand, int32 HandIndex)
{
	if (HandIndex < 0 || HandIndex > 1 || !IsValid(Hand))
	{
		return;
	}

	if (SteeringHandIndex == HandIndex && HandInteractions[HandIndex].Target.Get() == SteeringWheel.Get())
	{
		UpdateSteeringFromHand(Hand);
	}
}

void UBusDriveControlComponent::EndHandInteraction(USceneComponent* Hand, int32 HandIndex)
{
	if (HandIndex < 0 || HandIndex > 1)
	{
		return;
	}

	FHandInteraction& Interaction = HandInteractions[HandIndex];
	if (Interaction.Hand.IsValid() && Hand && Interaction.Hand.Get() != Hand)
	{
		return;
	}

	if (UStaticMeshComponent* PressedButton = Cast<UStaticMeshComponent>(Interaction.Target.Get()))
	{
		if (PressedButton != SteeringWheel.Get())
		{
			PressedButton->SetRelativeLocation(Interaction.OriginalRelativeLocation);
		}
	}

	if (SteeringHandIndex == HandIndex)
	{
		SteeringHandIndex = INDEX_NONE;
	}

	Interaction.Hand.Reset();
	Interaction.Target.Reset();
}

void UBusDriveControlComponent::SelectNeutral()
{
	SelectedGear = EDriveGear::Neutral;
}

void UBusDriveControlComponent::FindAndConfigureControls()
{
	ForwardButton = FindMeshByName(ForwardButtonName);
	ReverseButton = FindMeshByName(ReverseButtonName);
	NeutralButton = FindMeshByName(NeutralButtonName);
	SteeringWheel = FindMeshByName(SteeringWheelName);

	ConfigureControlMesh(ForwardButton.Get());
	ConfigureControlMesh(ReverseButton.Get());
	ConfigureControlMesh(NeutralButton.Get());
	ConfigureControlMesh(SteeringWheel.Get());
}

void UBusDriveControlComponent::ConfigureControlMesh(UStaticMeshComponent* Component)
{
	if (!IsValid(Component))
	{
		return;
	}

	Component->SetMobility(EComponentMobility::Movable);
	Component->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Component->SetCollisionResponseToAllChannels(ECR_Ignore);
	Component->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

UStaticMeshComponent* UBusDriveControlComponent::FindMeshByName(const FName& ComponentName) const
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}

	TArray<UStaticMeshComponent*> MeshComponents;
	Owner->GetComponents(MeshComponents);
	for (UStaticMeshComponent* Component : MeshComponents)
	{
		if (IsValid(Component) && Component->GetFName() == ComponentName)
		{
			return Component;
		}
	}

	return nullptr;
}

FVector UBusDriveControlComponent::GetWheelHandDirection(USceneComponent* Hand) const
{
	if (!SteeringWheel.IsValid() || !IsValid(Hand))
	{
		return FVector::ZeroVector;
	}

	FVector HandInParentSpace = FVector::ZeroVector;
	if (USceneComponent* Parent = SteeringWheel->GetAttachParent())
	{
		HandInParentSpace = Parent->GetComponentTransform().InverseTransformPosition(Hand->GetComponentLocation());
	}
	else if (AActor* Owner = GetOwner())
	{
		HandInParentSpace = Owner->GetActorTransform().InverseTransformPosition(Hand->GetComponentLocation());
	}

	const FVector HandInWheelBase = SteeringBaseRelativeTransform.InverseTransformPosition(HandInParentSpace);
	const FVector Axis = SteeringAxisLocal.IsNearlyZero()
		? FVector::XAxisVector
		: SteeringAxisLocal.GetSafeNormal();
	return FVector::VectorPlaneProject(HandInWheelBase, Axis).GetSafeNormal();
}

void UBusDriveControlComponent::UpdateSteeringFromHand(USceneComponent* Hand)
{
	if (!SteeringWheel.IsValid() || !IsValid(Hand))
	{
		return;
	}

	const FVector CurrentDirection = GetWheelHandDirection(Hand);
	if (CurrentDirection.IsNearlyZero() || PreviousWheelHandDirection.IsNearlyZero())
	{
		PreviousWheelHandDirection = CurrentDirection;
		return;
	}

	const FVector Axis = SteeringAxisLocal.IsNearlyZero()
		? FVector::XAxisVector
		: SteeringAxisLocal.GetSafeNormal();
	const float SinAngle = FVector::DotProduct(Axis,
		FVector::CrossProduct(PreviousWheelHandDirection, CurrentDirection));
	const float CosAngle = FVector::DotProduct(PreviousWheelHandDirection, CurrentDirection);
	const float DeltaAngle = FMath::RadiansToDegrees(FMath::Atan2(SinAngle, CosAngle));
	SteeringGrabAccumulatedAngle += DeltaAngle;
	PreviousWheelHandDirection = CurrentDirection;

	const float SafeMaxAngle = FMath::Max(1.0f, MaxSteeringAngle);
	SteeringAngleDegrees = FMath::Clamp(
		SteeringGrabStartAngle + SteeringGrabAccumulatedAngle, -SafeMaxAngle, SafeMaxAngle);

	const float AppliedDelta = SteeringAngleDegrees - SteeringGrabStartAngle;
	const FQuat WheelDelta(Axis, FMath::DegreesToRadians(AppliedDelta));
	SteeringWheel->SetRelativeRotation(
		(SteeringBaseRelativeTransform.GetRotation() * WheelDelta).Rotator());
}

void UBusDriveControlComponent::MoveBus(float DeltaTime)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	switch (SelectedGear)
	{
	case EDriveGear::Forward:
		CurrentSpeed = FMath::Clamp(CurrentSpeed + FMath::Max(0.0f, Acceleration) * DeltaTime,
			-FMath::Max(0.0f, MaxReverseSpeed), FMath::Max(0.0f, MaxForwardSpeed));
		break;
	case EDriveGear::Reverse:
		CurrentSpeed = FMath::Clamp(CurrentSpeed - FMath::Max(0.0f, Acceleration) * DeltaTime,
			-FMath::Max(0.0f, MaxReverseSpeed), FMath::Max(0.0f, MaxForwardSpeed));
		break;
	case EDriveGear::Neutral:
	default:
		CurrentSpeed = FMath::FInterpConstantTo(CurrentSpeed, 0.0f, DeltaTime,
			FMath::Max(0.0f, BrakeDeceleration));
		break;
	}

	if (FMath::Abs(CurrentSpeed) < 0.1f)
	{
		CurrentSpeed = 0.0f;
	}

	const float ForwardLimit = FMath::Max(1.0f, MaxForwardSpeed);
	const float SpeedRatio = FMath::Clamp(FMath::Abs(CurrentSpeed) / ForwardLimit, 0.0f, 1.0f);
	const float SteeringInput = FMath::Clamp(SteeringAngleDegrees / FMath::Max(1.0f, MaxSteeringAngle), -1.0f, 1.0f);
	if (FMath::Abs(CurrentSpeed) > SteeringDeadSpeed && !FMath::IsNearlyZero(SteeringInput))
	{
		const float YawRate = SteeringInput * MaxYawRate * SpeedRatio * FMath::Sign(CurrentSpeed);
		FHitResult RotationHit;
		Owner->AddActorWorldRotation(FRotator(0.0f, YawRate * DeltaTime, 0.0f), true,
			&RotationHit, ETeleportType::None);
	}

	const FVector Delta = Owner->GetActorForwardVector() * CurrentSpeed * DeltaTime;
	FHitResult MoveHit;
	Owner->AddActorWorldOffset(Delta, true, &MoveHit, ETeleportType::None);
	if (MoveHit.bBlockingHit)
	{
		CurrentSpeed = 0.0f;
		SelectedGear = EDriveGear::Neutral;
	}
}
