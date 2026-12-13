#include "GameManager.h"
#include "Time.h"
#include "Kismet/GameplayStatics.h"

AGameManager::AGameManager()
{
	ActualState = EGameEstates::Start;
}

void AGameManager::BeginPlay()
{
	Super::BeginPlay();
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
void AGameManager::ActivateStart(){};
void AGameManager::ActivatePreparation() 
{
	FindTime();

	// Put the game in the morning
	if (Time)
	{
		Time->SetDay();
	}

};
void AGameManager::ActivateDay() 
{
	FindTime();

	// Start the day cycle (sun starts moving)
	if (Time)
	{
		Time->StartDay();
	}
};
void AGameManager::ActivateNight() {};
void AGameManager::ActivateSleep() {};
