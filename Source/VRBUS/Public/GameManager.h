#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EGameEstates.h"
#include "GameManager.generated.h"

class ATime;
class ABusStop;

UCLASS()

class VRBUS_API AGameManager : public AGameModeBase
{
	GENERATED_BODY()
public:
	AGameManager();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager|Estado")
	EGameEstates ActualState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "References")
	ATime* Time = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "References")
	TArray<ABusStop*> BusStops;

	UFUNCTION(BlueprintCallable, Category = "GameManager|Flujo")
	void ActiveActualState();

	UFUNCTION(BlueprintCallable, Category = "GameManager|Flujo")
	void EndActualState();

private:
	virtual void BeginPlay() override;

	void ActivateStart();
	void ActivatePreparation();
	void ActivateDay();
	void ActivateNight();
	void ActivateSleep();

	void FindTime();
	void FindBusStops();
	void SetAllBusStopsSpawning(bool bEnable);
};
