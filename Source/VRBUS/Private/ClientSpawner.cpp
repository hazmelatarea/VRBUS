// Fill out your copyright notice in the Description page of Project Settings.


#include "ClientSpawner.h"

// Sets default values
AClientSpawner::AClientSpawner()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

}

// Called when the game starts or when spawned
void AClientSpawner::BeginPlay()
{
	Super::BeginPlay();
	
}

AClients* AClientSpawner::SpawnRandomClient()
{
	// Seguridad: evitar crash si el array está vacío
	if (ClientClasses.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("ClientSpawner: El array ClientClasses esta vacio!"));
		return nullptr;
	}

	// Elegir un índice aleatorio válido
	const int32 RandomIndex = FMath::RandRange(0, ClientClasses.Num() - 1);
	TSubclassOf<AClients> SelectedClass = ClientClasses[RandomIndex];

	if (!SelectedClass || !GetWorld())
	{
		return nullptr;
	}

	// Configurar parámetros de Spawn (ajustar ligeramente si choca con el suelo)
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	// Crear el cliente en la posición y rotación del Spawner
	return GetWorld()->SpawnActor<AClients>(
		SelectedClass,
		GetActorLocation(),
		GetActorRotation(),
		SpawnParams
	);
}
