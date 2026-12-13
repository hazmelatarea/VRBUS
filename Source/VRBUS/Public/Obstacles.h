#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "TimerManager.h"
#include "Obstacles.generated.h"

class UBoxComponent;
class USceneComponent;

//Mortal Obstacle touch
DECLARE_MULTICAST_DELEGATE_OneParam(FOnDayRestartRequested, AActor*);

UCLASS()
class VRBUS_API AObstacles : public AActor
{
	GENERATED_BODY()

public:
	AObstacles();

	// Obstacle.Slow, Obstacle.Deadly
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle")
	FGameplayTag ObstacleType;

	//Speed reduction multiplier, 0.0= no movement, 1.0= no effect just for the slow type
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float VelocityReduction = 0.5f;

	//Fit the broad-phase box automatically to all the meshes of this actor
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle")
	bool bAutoFitTrigger = true;

	//Extra margin of the broad-phase box on each side (cm)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle")
	FVector TriggerMargin = FVector(50.f, 50.f, 50.f);

	//How often the real shape is checked while someone is near (seconds)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle", meta = (ClampMin = "0.01"))
	float CheckInterval = 0.05f;

	//How close to the mesh counts as touching it (cm)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Obstacle", meta = (ClampMin = "0.0"))
	float ContactTolerance = 10.f;

	//Restart the day when the player dies
	static FOnDayRestartRequested OnDayRestartRequested;

	//Apply the effect of the obstacle to the player
	UFUNCTION(BlueprintCallable, Category = "Obstacles")
	void ApplyEffect(AActor* Other);

	//Remove the effect (slow only)
	UFUNCTION(BlueprintCallable, Category = "Obstacles")
	void RemoveEffect(AActor* Other);

	//Slow down
	UFUNCTION(BlueprintCallable, Category = "Obstacles")
	void SlowDownBus(AActor* Other);

	//Mortal Effect
	UFUNCTION(BlueprintCallable, Category = "Obstacles")
	void KillPlayer(AActor* Other);

	//Fits the broad-phase box to the meshes
	virtual void OnConstruction(const FTransform& Transform) override;

protected:

	virtual void BeginPlay() override;

	//Root of the actor, never moves the trigger or the meshes by itself
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Obstacles")
	USceneComponent* SceneRoot;

	//Broad-phase box: only detects who is near
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Obstacles")
	UBoxComponent* Trigger;

	//Actors inside the box (with a count of overlapping components)
	TMap<TWeakObjectPtr<AActor>, int32> Candidates;

	//Actors that are really touching the mesh shape
	TSet<TWeakObjectPtr<AActor>> Inside;

	FTimerHandle CheckTimer;

	//Checks if the actor touches the real shape of any mesh
	bool IsTouchingMesh(AActor* Other) const;

	//Runs on the timer while there are candidates
	void CheckShape();

	UFUNCTION()
	void OnBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};