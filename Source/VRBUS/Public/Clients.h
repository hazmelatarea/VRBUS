#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SphereComponent.h"
#include "Clients.generated.h"

class APlaye;

UCLASS()
class VRBUS_API AClients : public AActor
{
    GENERATED_BODY()

public:

    AClients();

protected:

    virtual void BeginPlay() override;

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

public:

    // Dar dinero y destruir objeto
    UFUNCTION(BlueprintCallable, Category = "Cliente")
    void HacerFeliz(int Money, AActor* Objeto);

    // Referencia al jugador
    UPROPERTY()
    APlaye* Playe = nullptr;

    UFUNCTION(BlueprintCallable, Category = "Stats")
    void SetPlaye(APlaye* Player);

    virtual void Tick(float DeltaTime) override;

private:
	int TipoDPedidoDCliente = 0;
};