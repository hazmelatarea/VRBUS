#include "BusStop.h"
#include "Components/SphereComponent.h"
#include "Components/BoxComponent.h"
#include "Components/ChildActorComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ClientSpawner.h"
#include "Clients.h"
#include "Playe.h"

ABusStop::ABusStop()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootScene;

	ActivationZone = CreateDefaultSubobject<USphereComponent>(TEXT("ActivationZone"));
	ActivationZone->SetupAttachment(RootComponent);
	ActivationZone->SetCollisionProfileName(TEXT("Trigger"));
	ActivationZone->SetGenerateOverlapEvents(true);

	DropOffZone = CreateDefaultSubobject<UBoxComponent>(TEXT("DropOffZone"));
	DropOffZone->SetupAttachment(RootComponent);
	DropOffZone->SetBoxExtent(FVector(150.0f, 150.0f, 100.0f));
	DropOffZone->SetCollisionProfileName(TEXT("Trigger"));
	DropOffZone->SetGenerateOverlapEvents(true);
}

void ABusStop::BeginPlay()
{
	Super::BeginPlay();

	TArray<UChildActorComponent*> ChildActorComps;
	GetComponents<UChildActorComponent>(ChildActorComps);

	for (UChildActorComponent* ChildComp : ChildActorComps)
	{
		if (ChildComp && ChildComp->GetChildActor())
		{
			if (AClientSpawner* FoundSpawner = Cast<AClientSpawner>(ChildComp->GetChildActor()))
			{
				Spawners.Add(FoundSpawner);
			}
		}
	}

	ActivationZone->OnComponentBeginOverlap.AddDynamic(this, &ABusStop::OnZoneBeginOverlap);
	ActivationZone->OnComponentEndOverlap.AddDynamic(this, &ABusStop::OnZoneEndOverlap);
	DropOffZone->OnComponentBeginOverlap.AddDynamic(this, &ABusStop::OnDropOffBeginOverlap);

	OnStopIDTextUpdated(GetStopIDText());
}

void ABusStop::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	OnStopIDTextUpdated(GetStopIDText());
}

void ABusStop::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ABusStop::EnableSpawning()
{
	bCanSpawnClients = true;

	// Si el Player ya estaba dentro de la esfera cuando empezó el día, spawnea de inmediato
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (PlayerPawn && ActivationZone->IsOverlappingActor(PlayerPawn) && SpawnedClients.Num() == 0)
	{
		SpawnRandomClientsAtStop();
	}
}

void ABusStop::DisableSpawning()
{
	bCanSpawnClients = false;
	CleanupUncollectedClients();
}

FText ABusStop::GetStopIDText() const
{
	if (const UEnum* EnumPtr = StaticEnum<EBusStopID>())
	{
		return EnumPtr->GetDisplayNameTextByValue(static_cast<int64>(StopID));
	}
	return FText::GetEmpty();
}

EBusStopID ABusStop::GetRandomOtherDestination() const
{
	TArray<EBusStopID> PossibleStops = {
		EBusStopID::A,
		EBusStopID::B,
		EBusStopID::C,
		EBusStopID::D
	};

	PossibleStops.Remove(StopID);

	const int32 RandomIndex = FMath::RandRange(0, PossibleStops.Num() - 1);
	return PossibleStops[RandomIndex];
}

void ABusStop::OnZoneBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Candado 1: Si no es de día, bloquea el spawn al acercarse
	if (!bCanSpawnClients) return;

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (OtherActor && OtherActor == PlayerPawn)
	{
		if (SpawnedClients.Num() == 0)
		{
			SpawnRandomClientsAtStop();
		}
	}
}

void ABusStop::OnZoneEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (OtherActor && OtherActor == PlayerPawn)
	{
		CleanupUncollectedClients();
	}
}

void ABusStop::OnDropOffBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (AClients* EnteringClient = Cast<AClients>(OtherActor))
	{
		if (EnteringClient->DestinationStopID == StopID)
		{
			// Sumar dinero al jugador por dejar al cliente en su destino
			if (APlaye* Player = Cast<APlaye>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)))
			{
				Player->ChangeMoney(10.0f);
			}

			SpawnedClients.Remove(EnteringClient);
			EnteringClient->Destroy();
		}
	}
}

void ABusStop::SpawnRandomClientsAtStop()
{
	// Candado 2: Ninguna llamada externa o interna puede spawnear si bCanSpawnClients es false
	if (!bCanSpawnClients || Spawners.Num() == 0) return;

	const int32 ClientsToSpawn = FMath::RandRange(0, Spawners.Num());
	if (ClientsToSpawn == 0) return;

	TArray<AClientSpawner*> ShuffledSpawners = Spawners;
	for (int32 i = ShuffledSpawners.Num() - 1; i > 0; --i)
	{
		int32 RandomIndex = FMath::RandRange(0, i);
		ShuffledSpawners.Swap(i, RandomIndex);
	}

	for (int32 i = 0; i < ClientsToSpawn; ++i)
	{
		if (ShuffledSpawners[i])
		{
			AClients* NewClient = ShuffledSpawners[i]->SpawnRandomClient();
			if (NewClient)
			{
				NewClient->SetDestinationStop(GetRandomOtherDestination());
				SpawnedClients.Add(NewClient);
			}
		}
	}
}

void ABusStop::CleanupUncollectedClients()
{
	for (AClients* Client : SpawnedClients)
	{
		if (IsValid(Client) && !Client->bIsProtectedFromDespawn)
		{
			Client->Destroy();
		}
	}

	SpawnedClients.Empty();
}
