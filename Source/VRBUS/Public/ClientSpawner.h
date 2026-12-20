// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ClientSpawner.generated.h"

class AClients;

UCLASS()
class VRBUS_API AClientSpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AClientSpawner();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	TArray<TSubclassOf<AClients>> ClientClasses;

	UFUNCTION(BlueprintCallable, Category = "Spawner")
	AClients* SpawnRandomClient();
};
