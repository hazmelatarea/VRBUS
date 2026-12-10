#include "Bus.h"
#include "Engine/World.h"

ABus::ABus()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ABus::BeginPlay()
{
	Super::BeginPlay();
}

void ABus::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ABus::DriveUp()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float DeltaSeconds = World->GetDeltaSeconds();

	Speed = FMath::Clamp(Speed + (DeltaSeconds * AccelerationRate), 0.0f, SpeedMax);
	AddActorLocalOffset(FVector(Speed * DeltaSeconds, 0.0f, 0.0f), false, nullptr, ETeleportType::None);
}

void ABus::DriveDown()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float DeltaSeconds = World->GetDeltaSeconds();

	// En el Blueprint el pin Min es (SpeedMax * -0.5) y el pin Max es 1.0
	const float MinSpeed = SpeedMax * -0.5f;
	const float MaxSpeed = 1.0f;

	Speed = FMath::Clamp(Speed - (DeltaSeconds * AccelerationRate), MinSpeed, MaxSpeed);
	AddActorLocalOffset(FVector(Speed * DeltaSeconds, 0.0f, 0.0f), false, nullptr, ETeleportType::None);
}

void ABus::DriveLeft()
{
	if (FMath::Abs(Speed) <= MinSpeedToSteer)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float DeltaSeconds = World->GetDeltaSeconds();
	const float SpeedRatio = FMath::IsNearlyZero(SpeedMax) ? 0.0f : (Speed / SpeedMax);
	const float DeltaYaw = (DeltaSeconds * -TurnRate) * SpeedRatio;

	AddActorLocalRotation(FRotator(0.0f, DeltaYaw, 0.0f), false, nullptr, ETeleportType::None);
}

void ABus::DriveRight()
{
	if (FMath::Abs(Speed) <= MinSpeedToSteer)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float DeltaSeconds = World->GetDeltaSeconds();
	const float SpeedRatio = FMath::IsNearlyZero(SpeedMax) ? 0.0f : (Speed / SpeedMax);
	const float DeltaYaw = (DeltaSeconds * TurnRate) * SpeedRatio;

	AddActorLocalRotation(FRotator(0.0f, DeltaYaw, 0.0f), false, nullptr, ETeleportType::None);
}

void ABus::ApplyUpgrade_Implementation(UObject* Upgrade)
{
	if (!IsValid(Upgrade))
	{
		return;
	}

	AppliedUpgrades.AddUnique(Upgrade);
}