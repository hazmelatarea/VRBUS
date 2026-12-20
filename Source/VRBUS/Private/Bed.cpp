#include "Bed.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameManager.h"

ABed::ABed()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootScene;

	BedMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BedMesh"));
	BedMesh->SetupAttachment(RootComponent);

	SleepTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("SleepTrigger"));
	SleepTrigger->SetupAttachment(RootComponent);
	SleepTrigger->SetBoxExtent(FVector(120.0f, 80.0f, 80.0f));
	SleepTrigger->SetCollisionProfileName(TEXT("Trigger"));
	SleepTrigger->SetGenerateOverlapEvents(true);
}

void ABed::BeginPlay()
{
	Super::BeginPlay();

	SleepTrigger->OnComponentBeginOverlap.AddDynamic(this, &ABed::OnBedBeginOverlap);
}

void ABed::OnBedBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	if (OtherActor && OtherActor == PlayerPawn)
	{
		if (AGameManager* GM = Cast<AGameManager>(UGameplayStatics::GetGameMode(GetWorld())))
		{
			// Solo permite dormir si es de noche
			if (GM->ActualState == EGameEstates::Night)
			{
				GM->EndActualState();
			}
		}
	}
}
