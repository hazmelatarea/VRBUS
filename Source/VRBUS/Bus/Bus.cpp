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

void ABus::DriveUp()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float DeltaSeconds = World->GetDeltaSeconds();

	Speed = FMath::Clamp(Speed + (DeltaSeconds * 500.0f), 0.0f, SpeedMAX);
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

	// En el Blueprint el pin Min es (SpeedMAX * -0.5) y el pin Max es 1.0
	const float MinSpeed = SpeedMAX * -0.5f;
	const float MaxSpeed = 1.0f;

	Speed = FMath::Clamp(Speed - (DeltaSeconds * 500.0f), MinSpeed, MaxSpeed);
	AddActorLocalOffset(FVector(Speed * DeltaSeconds, 0.0f, 0.0f), false, nullptr, ETeleportType::None);
}

void ABus::DriveLeft()
{
	if (FMath::Abs(Speed) <= 10.0f)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float DeltaSeconds = World->GetDeltaSeconds();
	const float SpeedRatio = FMath::IsNearlyZero(SpeedMAX) ? 0.0f : (Speed / SpeedMAX);
	const float DeltaYaw = (DeltaSeconds * -60.0f) * SpeedRatio;

	AddActorLocalRotation(FRotator(0.0f, DeltaYaw, 0.0f), false, nullptr, ETeleportType::None);
}

void ABus::DriveRight()
{
	if (FMath::Abs(Speed) <= 10.0f)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float DeltaSeconds = World->GetDeltaSeconds();
	const float SpeedRatio = FMath::IsNearlyZero(SpeedMAX) ? 0.0f : (Speed / SpeedMAX);
	const float DeltaYaw = (DeltaSeconds * 60.0f) * SpeedRatio;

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

void ABus::Steer(float SteerInput)
{
	const float ClampedSteer = FMath::Clamp(SteerInput, -1.0f, 1.0f);
	if (FMath::IsNearlyZero(ClampedSteer, 0.05f) || FMath::Abs(Speed) <= 10.0f)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float DeltaSeconds = World->GetDeltaSeconds();
	const float SpeedRatio = FMath::IsNearlyZero(SpeedMAX) ? 0.0f : (Speed / SpeedMAX);
	const float DeltaYaw = DeltaSeconds * TurnSpeedDegPerSec * ClampedSteer * SpeedRatio;

	AddActorLocalRotation(FRotator(0.0f, DeltaYaw, 0.0f), false, nullptr, ETeleportType::None);
}