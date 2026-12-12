#include "Time.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
#include "GameManager.h" 

// Sets default values
ATime::ATime()
{
	// Set this actor to call Tick() every frame
	PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void ATime::BeginPlay()
{
	Super::BeginPlay();

	// Start the game with the sun in the morning position
	SetDay();
}

void ATime::StartDay()
{
	// Always start from the morning
	ElapsedTime = 0.0f;
	DayProgress = 0.0f;
	bDayRunning = true;
	UpdateSun();
}

void ATime::SetDay()
{
	// Put the game in the morning without running the clock
	bDayRunning = false;
	ElapsedTime = 0.0f;
	DayProgress = 0.0f;
	UpdateSun();
}

void ATime::SetDayDurationMinutes(float NewDurationMinutes)
{
	DayDurationMinutes = FMath::Max(0.1f, NewDurationMinutes);

	// Keep the current progress so the sun does not jump if changed mid-day
	ElapsedTime = DayProgress * DayDurationMinutes * 60.0f;
}

// Called every frame
void ATime::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bDayRunning)
	{
		return;
	}

	const float DayDurationSeconds = DayDurationMinutes * 60.0f;

	ElapsedTime += DeltaTime;
	DayProgress = FMath::Clamp(ElapsedTime / DayDurationSeconds, 0.0f, 1.0f);

	UpdateSun();

	if (DayProgress >= 1.0f)
	{
		OnNightReached();
	}
}

void ATime::UpdateSun()
{
	if (!Sun)
	{
		return;
	}

	// Interpolate the sun pitch from morning to night
	const float Pitch = FMath::Lerp(MorningPitch, NightPitch, DayProgress);
	Sun->SetActorRotation(FRotator(Pitch, SunYaw, 0.0f));
}

void ATime::OnNightReached()
{
	// Stop the clock so this is only called once
	bDayRunning = false;

	// Night has come: tell the GameManager to change to the next state
	if (GameManager)
	{
		GameManager->EndActualState();
	}
}
