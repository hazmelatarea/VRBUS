#include "Clients.h"

AClients::AClients()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AClients::BeginPlay()
{
	Super::BeginPlay();
	OnDestinationTextUpdated(GetDestinationStopText());
}

void AClients::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	OnDestinationTextUpdated(GetDestinationStopText());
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
