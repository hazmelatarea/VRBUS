#include "GarageZone.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameManager.h"

AGarageZone::AGarageZone()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootScene;

	GarageBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("GarageBounds"));
	GarageBounds->SetupAttachment(RootComponent);
	GarageBounds->SetBoxExtent(FVector(400.0f, 400.0f, 200.0f));
	GarageBounds->SetCollisionProfileName(TEXT("Trigger"));
	GarageBounds->SetGenerateOverlapEvents(true);
}

void AGarageZone::BeginPlay()
{
	Super::BeginPlay();

	GarageBounds->OnComponentEndOverlap.AddDynamic(this, &AGarageZone::OnGarageEndOverlap);
}

void AGarageZone::OnGarageEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (OtherActor && OtherActor == PlayerPawn)
	{
		if (AGameManager* GM = Cast<AGameManager>(UGameplayStatics::GetGameMode(GetWorld())))
		{
			// Solo termina Preparation si el juego está actualmente en Preparation
			if (GM->ActualState == EGameEstates::Preparation)
			{
				GM->EndActualState();
			}
		}
	}
}
