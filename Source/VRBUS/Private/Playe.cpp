#include "Playe.h"
#include "Controler.h"
#include "SpeedModifierComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"
#include "Camera/CameraComponent.h"
#include "InterfaceTablet.h"

APlaye::APlaye()
{
	PrimaryActorTick.bCanEverTick = false;

	AutoPossessPlayer = EAutoReceiveInput::Player0;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(40.f);
	Collision->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = Collision;

	VRController = CreateDefaultSubobject<UControler>(TEXT("VRController"));
	SpeedModifier = CreateDefaultSubobject<USpeedModifierComponent>(TEXT("SpeedModifier"));


}
void APlaye::SetInterfaceTablet(UInterfaceTablet* Tablet)
{
	InterfaceTablet = Tablet;
}
void APlaye::ChangeMoney(float Amount)
{
	if (!IsAlive || !CanAfford(-Amount)) return;
	Money += Amount;

	if (InterfaceTablet)
	{
		InterfaceTablet->CambiarDinero(Money);
	}
}

bool APlaye::CanAfford(float Amount) const
{
	return Money >= Amount;
}

bool APlaye::EnterBusDrivingMode(AActor* Bus)
{
	if (!IsValid(Bus))
	{
		return false;
	}

	if (DrivingBus == Bus)
	{
		return true;
	}

	ExitBusDrivingMode();
	if (!AttachToActor(Bus, FAttachmentTransformRules::KeepWorldTransform))
	{
		return false;
	}

	DrivingBus = Bus;
	if (Collision)
	{
		CollisionBeforeDriving = Collision->GetCollisionEnabled();
		Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	return true;
}

bool APlaye::EnterBusSeatMode(AActor* Bus, const FTransform& SeatView, const FTransform& ExitView)
{
	if (!IsValid(Bus) || !FindComponentByClass<UCameraComponent>())
	{
		return false;
	}

	if (!EnterBusDrivingMode(Bus))
	{
		return false;
	}

	DriverExitViewRelative = ExitView.GetRelativeTransform(Bus->GetActorTransform());
	bHasDriverExitView = true;
	AlignCameraToView(SeatView);
	return true;
}

void APlaye::ExitBusDrivingMode()
{
	if (bHasDriverExitView && IsValid(DrivingBus))
	{
		const FTransform ExitViewWorld = DriverExitViewRelative * DrivingBus->GetActorTransform();
		AlignCameraToView(ExitViewWorld);
	}
	bHasDriverExitView = false;

	if (IsValid(DrivingBus) && GetAttachParentActor() == DrivingBus)
	{
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	}

	if (Collision)
	{
		Collision->SetCollisionEnabled(CollisionBeforeDriving);
	}
	DrivingBus = nullptr;
}

void APlaye::AlignCameraToView(const FTransform& ViewTransform)
{
	UCameraComponent* Camera = FindComponentByClass<UCameraComponent>();
	if (!Camera)
	{
		return;
	}

	const float YawDelta = FMath::FindDeltaAngleDegrees(
		Camera->GetComponentRotation().Yaw,
		ViewTransform.GetRotation().Rotator().Yaw);
	AddActorWorldRotation(FRotator(0.0f, YawDelta, 0.0f), false);
	AddActorWorldOffset(ViewTransform.GetLocation() - Camera->GetComponentLocation(), false);
}

bool APlaye::IsDrivingBus() const
{
	return IsValid(DrivingBus);
}

void APlaye::Die()
{
	if (!IsAlive) return;
	ExitBusDrivingMode();
	IsAlive = false;
	OnDied.Broadcast();
}
