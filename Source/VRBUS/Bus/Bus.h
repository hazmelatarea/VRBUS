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

	UFUNCTION(BlueprintCallable, Category = "Bus|Drive")
	virtual void DriveUp();

	UFUNCTION(BlueprintCallable, Category = "Bus|Drive")
	virtual void DriveDown();

	UFUNCTION(BlueprintCallable, Category = "Bus|Drive")
	virtual void DriveLeft();

	UFUNCTION(BlueprintCallable, Category = "Bus|Drive")
	virtual void DriveRight();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Bus|Upgrades")
	void ApplyUpgrade(UObject* Upgrade);
	virtual void ApplyUpgrade_Implementation(UObject* Upgrade);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus|Movement")
	float Speed = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus|Movement")
	float SpeedMax = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus|State")
	bool Door = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus|Seats")
	int AvailableSeats = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus|Seats")
	int OccupiedSeats = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus|Upgrades")
	TArray<TObjectPtr<UObject>> AppliedUpgrades;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus|Movement")
	int DriveMode = 0;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus|Drive")
	float MinSpeedToSteer = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus|Drive")
	float AccelerationRate = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus|Drive")
	float TurnRate = 60.0f;
};