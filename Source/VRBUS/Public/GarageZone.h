#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GarageZone.generated.h"

class UBoxComponent;

UCLASS()
class VRBUS_API AGarageZone : public AActor
{
	GENERATED_BODY()

public:
	AGarageZone();

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* RootScene;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	UBoxComponent* GarageBounds;

private:
	UFUNCTION()
	void OnGarageEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};
