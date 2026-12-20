#include "GameManager.h"
#include "Time.h"
#include "BusStop.h"
#include "Kismet/GameplayStatics.h"

AGameManager::AGameManager()
{
	ActualState = EGameEstates::Start;
}

void AGameManager::BeginPlay()
{
	Super::BeginPlay();
	FindTime();
	FindBusStops();
	ActiveActualState();
}

void AGameManager::ActiveActualState()
{
	switch (ActualState)
	{
	case EGameEstates::Start:
		ActivateStart();
		break;
	case EGameEstates::Preparation:
		ActivatePreparation();
		break;
	case EGameEstates::Day:
		ActivateDay();
		break;
	case EGameEstates::Night:
		ActivateNight();
		break;
	case EGameEstates::Sleep:
		ActivateSleep();
		break;
	}
}

void AGameManager::EndActualState()
{
	switch (ActualState)
	{
	case EGameEstates::Start:
		ActualState = EGameEstates::Preparation;
		break;
	case EGameEstates::Preparation:
		ActualState = EGameEstates::Day;
		break;
	case EGameEstates::Day:
		ActualState = EGameEstates::Night;
		break;
	case EGameEstates::Night:
		ActualState = EGameEstates::Sleep;
		break;
	case EGameEstates::Sleep:
		ActualState = EGameEstates::Preparation;
		break;
	}
	ActiveActualState();
}

void AGameManager::FindTime()
{
	
	if (!Time)
	{
		Time = Cast<ATime>(UGameplayStatics::GetActorOfClass(this, ATime::StaticClass()));
	}
}

void AGameManager::FindBusStops()
{
	if (BusStops.Num() == 0)
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsOfClass(this, ABusStop::StaticClass(), FoundActors);

		for (AActor* Actor : FoundActors)
		{
			if (ABusStop* Stop = Cast<ABusStop>(Actor))
			{
				BusStops.Add(Stop);
			}
		}
	}
}

void AGameManager::SetAllBusStopsSpawning(bool bEnable)
{
	FindBusStops();

	for (ABusStop* Stop : BusStops)
	{
		if (IsValid(Stop))
		{
			if (bEnable)
			{
				Stop->EnableSpawning();
			}
			else
			{
				Stop->DisableSpawning();
			}
		}
	}
}

void AGameManager::ActivateStart()
{
	SetAllBusStopsSpawning(false);
	EndActualState();
}

void AGameManager::ActivatePreparation()
{
	FindTime();
	SetAllBusStopsSpawning(false);

	// Put the game in the morning
	if (Time)
	{
		Time->SetDay();
	}
}

void AGameManager::ActivateDay() 
{
	FindTime();
	SetAllBusStopsSpawning(true);

	// Start the day cycle (sun starts moving)
	if (Time)
	{
		Time->StartDay();
	}
}

void AGameManager::ActivateNight()
{
	SetAllBusStopsSpawning(false);
}

void AGameManager::ActivateSleep()
{
	SetAllBusStopsSpawning(false);
	EndActualState();
}
