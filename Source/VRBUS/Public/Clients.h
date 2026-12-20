#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SphereComponent.h"
#include "BusStopTypes.h"
#include "Clients.generated.h"

UCLASS()
class VRBUS_API AClients : public AActor
{
	GENERATED_BODY()

public:
	AClients();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	// Referencia al Sphere Collision existente en el Blueprint
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collision")
	USphereComponent* ItemDeliveryZo;

	// Detectar objetos
	UFUNCTION()
	void DetectarObjeto(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Client Data")
	int TipoDPedidoDCliente = 0;
public:
	virtual void Tick(float DeltaTime) override;

	// Dar dinero y destruir objeto
	UFUNCTION(BlueprintCallable, Category = "Cliente")
	void HacerFeliz(int Money, AActor* Objeto);

	// Referencia al jugador
	UPROPERTY()
	APlaye* Playe = nullptr;

	UFUNCTION(BlueprintCallable, Category = "Stats")
	void SetPlaye(APlaye* Player);

	// Protección para que la parada no lo destruya si el jugador ya lo cogió
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Client State")
	bool bIsProtectedFromDespawn = false;

	// Parada de destino (A, B, C o D)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Client Data")
	EBusStopID DestinationStopID = EBusStopID::A;

	// Llamar desde el evento OnGrabbed del GrabComponent en BP_Client
	UFUNCTION(BlueprintCallable, Category = "Client Actions")
	void MarkAsPickedUp();

	// Asigna el destino desde la BusStop y actualiza el texto del cartel
	UFUNCTION(BlueprintCallable, Category = "Client Actions")
	void SetDestinationStop(EBusStopID NewDestination);

	// Devuelve la letra del Enum directamente en formato FText ("A", "B", "C", "D")
	UFUNCTION(BlueprintPure, Category = "Client Data")
	FText GetDestinationStopText() const;

	// Evento que recibe BP_Client para pintar el texto en el cartel blanco
	UFUNCTION(BlueprintImplementableEvent, Category = "Client Events")
	void OnDestinationTextUpdated(const FText& NewDestinationText);


};
