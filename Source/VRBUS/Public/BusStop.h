#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BusStopTypes.h"
#include "BusStop.generated.h"

class USphereComponent;
class UBoxComponent;
class AClientSpawner;
class AClients;

UCLASS()
class VRBUS_API ABusStop : public AActor
{
	GENERATED_BODY()

public:
	ABusStop();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* RootScene;

	// Esfera grande para spawnear al acercarse el Player y limpiar al alejarse
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	USphereComponent* ActivationZone;

	// Rectángulo en la acera para entregar y eliminar al cliente si coincide la parada
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Components")
	UBoxComponent* DropOffZone;

	// Identificador de esta parada (A, B, C o D)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BusStop")
	EBusStopID StopID = EBusStopID::A;

	// Controla si esta parada tiene permiso para hacer spawn de clientes
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BusStop")
	bool bCanSpawnClients = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BusStop")
	TArray<AClientSpawner*> Spawners;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BusStop")
	TArray<AClients*> SpawnedClients;

	// Activa el spawn de clientes (llamado por GameManager en estado Day)
	UFUNCTION(BlueprintCallable, Category = "BusStop")
	void EnableSpawning();

	// Desactiva el spawn y limpia los clientes que seguían esperando (llamado por GameManager en Night/Start)
	UFUNCTION(BlueprintCallable, Category = "BusStop")
	void DisableSpawning();

	UFUNCTION(BlueprintCallable, Category = "BusStop")
	void SpawnRandomClientsAtStop();

	UFUNCTION(BlueprintCallable, Category = "BusStop")
	void CleanupUncollectedClients();

	// Devuelve la letra de StopID directamente en formato FText ("A", "B", "C", "D")
	UFUNCTION(BlueprintPure, Category = "BusStop")
	FText GetStopIDText() const;

	// Evento que recibe BP_BusStop para actualizar el cartel azul con letras blancas
	UFUNCTION(BlueprintImplementableEvent, Category = "BusStop Events")
	void OnStopIDTextUpdated(const FText& NewStopIDText);

private:
	// Elige una parada aleatoria distinta a StopID
	EBusStopID GetRandomOtherDestination() const;

	UFUNCTION()
	void OnZoneBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnZoneEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void OnDropOffBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
