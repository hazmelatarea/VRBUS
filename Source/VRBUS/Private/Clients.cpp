#include "Clients.h"
#include "Playe.h"

AClients::AClients()
{
    PrimaryActorTick.bCanEverTick = false;

    ItemDeliveryZo = nullptr;
}

void AClients::BeginPlay()
{
    Super::BeginPlay();
    TipoDPedidoDCliente = FMath::RandRange(0, 3);
    // Buscar el componente llamado ItemDeliveryZone
    ItemDeliveryZo = Cast<USphereComponent>(
        GetDefaultSubobjectByName(TEXT("ItemDeliveryZone"))
    );

    if (ItemDeliveryZo)
    {
        ItemDeliveryZo->OnComponentBeginOverlap.AddDynamic(
            this,
            &AClients::DetectarObjeto
        );

        UE_LOG(LogTemp, Warning, TEXT("ItemDeliveryZone encontrado"));
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("No se ha encontrado ItemDeliveryZone"));
    }
}

void AClients::SetPlaye(APlaye* Player)
{
    Playe = Player;
}

void AClients::DetectarObjeto(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult
)
{
    if (!OtherActor)
        return;
    if (TipoDPedidoDCliente == 1) {
    if (OtherActor->ActorHasTag(FName("Cascos")))
    {
        HacerFeliz(10, OtherActor);
    }
    }    if (TipoDPedidoDCliente == 2) {
    if (OtherActor->ActorHasTag(FName("Drink")))
    {
        HacerFeliz(15, OtherActor);
    }
    }
    if (TipoDPedidoDCliente == 3) {
    if (OtherActor->ActorHasTag(FName("Sandwich")))
    {
        HacerFeliz(20, OtherActor);
    }
    }
}

void AClients::HacerFeliz(int Money, AActor* Objeto)
{
    // Dar dinero al jugador
    if (Playe)
    {
        Playe->ChangeMoney(Money);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("No hay jugador asignado"));
    }

    // Destruir el objeto entregado
    if (Objeto)
    {
        Objeto->Destroy();
    }

    UE_LOG(LogTemp, Warning, TEXT("Cliente satisfecho: +%d monedas"), Money);
}

void AClients::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}