#include "Time.h"
#include "GameManager.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"


ATime::ATime()
{
	
	PrimaryActorTick.bCanEverTick = true;
}


void ATime::BeginPlay()
{
	Super::BeginPlay();

	
	if (!GameManager)
	{
		GameManager = Cast<AGameManager>(UGameplayStatics::GetGameMode(this));
	}

	// Find the sun automatically if it was not assigned in the editor
	if (!Sun)
	{
		Sun = Cast<ADirectionalLight>(UGameplayStatics::GetActorOfClass(this, ADirectionalLight::StaticClass()));
	}

	// Find the sky sphere automatically if it was not assigned in the editor
	if (!SkySphere)
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsOfClass(this, AActor::StaticClass(), FoundActors);
		for (AActor* Actor : FoundActors)
		{
			if (Actor && Actor->GetClass()->GetName().Contains(TEXT("Sky_Sphere")))
			{
				SkySphere = Actor;
				break;
			}
		}
	}

	// Remember the intensity set in the editor, but never accept a near-zero value
	if (Sun && Sun->GetLightComponent())
	{
		const float EditorIntensity = Sun->GetLightComponent()->Intensity;
		if (EditorIntensity > 1.0f)
		{
			MaxSunIntensity = EditorIntensity;
		}
	}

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
	RefreshSky();
}

void ATime::SetDay()
{
	// Put the game in the morning without running the clock
	bDayRunning = false;
	ElapsedTime = 0.0f;
	DayProgress = 0.0f;
	UpdateSun();
	RefreshSky();
}

void ATime::SetDayDurationMinutes(float NewDurationMinutes)
{
	DayDurationMinutes = FMath::Max(0.1f, NewDurationMinutes);

	// Keep the current progress so the sun does not jump if changed mid-day
	ElapsedTime = DayProgress * DayDurationMinutes * 60.0f;
}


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

	// Refresh the sky 10 times per second
	SkyRefreshTimer += DeltaTime;
	if (SkyRefreshTimer >= 0.1f)
	{
		SkyRefreshTimer = 0.0f;
		RefreshSky();
	}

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

	// Fade the light out when the sun goes below the horizon
	const float Height = FMath::Sin(FMath::DegreesToRadians(-Pitch));
	const float Intensity = MaxSunIntensity * FMath::Clamp(Height, 0.0f, 1.0f);

	if (ULightComponent* LightComp = Sun->GetLightComponent())
	{
		LightComp->SetIntensity(Intensity);
	}
}

void ATime::RefreshSky()
{
	if (!SkySphere)
	{
		return;
	}

	// Read the new sun direction from the directional light
	if (UFunction* UpdateFunction = SkySphere->FindFunction(TEXT("UpdateSunDirection")))
	{
		SkySphere->ProcessEvent(UpdateFunction, nullptr);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Time: UpdateSunDirection not found on SkySphere"));
	}

	// Then refresh the material so the colors are updated
	if (UFunction* RefreshFunction = SkySphere->FindFunction(TEXT("RefreshMaterial")))
	{
		SkySphere->ProcessEvent(RefreshFunction, nullptr);
	}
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