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
	OnDestinationTextUpdated(GetDestinationStopText());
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
	}
}

void AClients::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	OnDestinationTextUpdated(GetDestinationStopText());

}
void AClients::SetPlaye(APlaye* Player)
{
	Playe = Player;
}
void AClients::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AClients::MarkAsPickedUp()
{
	bIsProtectedFromDespawn = true;
}

void AClients::SetDestinationStop(EBusStopID NewDestination)
{
	DestinationStopID = NewDestination;
	OnDestinationTextUpdated(GetDestinationStopText());
}

FText AClients::GetDestinationStopText() const
{
	// Extrae directamente el nombre del Enum ("A", "B", "C" o "D")
	if (const UEnum* EnumPtr = StaticEnum<EBusStopID>())
	{
		return EnumPtr->GetDisplayNameTextByValue(static_cast<int64>(DestinationStopID));
	}
	return FText::GetEmpty();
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