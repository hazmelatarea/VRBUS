#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Bus.generated.h"

UCLASS()
class VRBUS_API ABus : public AActor
{
	GENERATED_BODY()

public:
	ABus();

	// --- Funciones ---
	UFUNCTION(BlueprintCallable, Category = "Bus")
	virtual void DriveUp();

	UFUNCTION(BlueprintCallable, Category = "Bus")
	virtual void DriveDown();

	UFUNCTION(BlueprintCallable, Category = "Bus")
	virtual void DriveLeft();

	UFUNCTION(BlueprintCallable, Category = "Bus")
	virtual void DriveRight();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Bus")
	void ApplyUpgrade(UObject* Upgrade);
	virtual void ApplyUpgrade_Implementation(UObject* Upgrade);

	UFUNCTION(BlueprintCallable, Category = "Bus")
	virtual void Steer(float SteerInput);

	// --- Variables ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus")
	float TurnSpeedDegPerSec = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus")
	float Speed = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus")
	float SpeedMAX = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus")
	bool Door = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus")
	int32 AvailableSeats = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus")
	int32 OccupiedSeats = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus")
	TArray<TObjectPtr<UObject>> AppliedUpgrades;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus")
	int32 DriveMode = 0;

protected:
	virtual void BeginPlay() override;
};