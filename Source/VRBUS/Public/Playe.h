#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Engine/EngineTypes.h"
#include "Playe.generated.h"

class UControler;
class USpeedModifierComponent;
class USphereComponent;
class UCameraComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerDied);

UCLASS()
class VRBUS_API APlaye : public APawn
{
	GENERATED_BODY()

public:
	APlaye();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "VR")
	USphereComponent* Collision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Speed")
	USpeedModifierComponent* SpeedModifier;

	// Player money
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Money = 0.f;

	// Player Alive status
	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	bool IsAlive = true;

	UPROPERTY(BlueprintAssignable, Category = "Stats")
	FOnPlayerDied OnDied;

	// Controller component for VR input and movement
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "VR")
	UControler* VRController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "VR|Driving")
	AActor* DrivingBus = nullptr;

	UFUNCTION(BlueprintCallable, Category = "VR|Driving")
	bool EnterBusDrivingMode(AActor* Bus);

	/** Enters the seat while preserving head tracking and remembers the bus-relative door exit view. */
	UFUNCTION(BlueprintCallable, Category = "VR|Driving")
	bool EnterBusSeatMode(AActor* Bus, const FTransform& SeatView, const FTransform& ExitView);

	UFUNCTION(BlueprintCallable, Category = "VR|Driving")
	void ExitBusDrivingMode();

	UFUNCTION(BlueprintPure, Category = "VR|Driving")
	bool IsDrivingBus() const;

	//Add money
	UFUNCTION(BlueprintCallable, Category = "Stats")
	void AddMoney(float Amount);

	//Spend money
	UFUNCTION(BlueprintCallable, Category = "Stats")
	bool SpendMoney(float Amount);

	//Checks if the player can afford the amount
	UFUNCTION(BlueprintPure, Category = "Stats")
	bool CanAfford(float Amount) const;

	UFUNCTION(BlueprintCallable, Category = "Stats")
	void Die();

private:
	ECollisionEnabled::Type CollisionBeforeDriving = ECollisionEnabled::QueryAndPhysics;
	FTransform DriverExitViewRelative;
	bool bHasDriverExitView = false;

	void AlignCameraToView(const FTransform& ViewTransform);
};
