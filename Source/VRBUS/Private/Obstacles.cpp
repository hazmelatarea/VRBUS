#include "Obstacles.h"
#include "Playe.h"
#include "SpeedModifierComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

//Use to restart the day when the player dies
FOnDayRestartRequested AObstacles::OnDayRestartRequested;

AObstacles::AObstacles()
{
	PrimaryActorTick.bCanEverTick = false;

	//Root without collision, so the trigger can be moved freely
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	//Broad-phase box
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(SceneRoot);
	Trigger->SetBoxExtent(FVector(100.f, 100.f, 50.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);
}

//Fit the box to a box that contains ALL the static meshes of the actor
void AObstacles::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (!bAutoFitTrigger || !Trigger || !SceneRoot) return;

	TArray<UStaticMeshComponent*> Meshes;
	GetComponents<UStaticMeshComponent>(Meshes);

	const FTransform RootTransform = SceneRoot->GetComponentTransform();
	FBox Combined(ForceInit);

	for (UStaticMeshComponent* Mesh : Meshes)
	{
		if (!Mesh || !Mesh->GetStaticMesh()) continue;
		if (Mesh->ComponentHasTag(TEXT("IgnoreTrigger"))) continue;

		//Wrong hierarchy: moving the trigger would move the mesh
		if (Mesh->IsAttachedTo(Trigger) || Trigger->IsAttachedTo(Mesh))
		{
			UE_LOG(LogTemp, Warning, TEXT("%s: Mesh '%s' and Trigger must both be children of SceneRoot"), *GetName(), *Mesh->GetName());
			return;
		}

		const FBox LocalBox = Mesh->GetStaticMesh()->GetBoundingBox();
		const FTransform MeshRel = Mesh->GetComponentTransform().GetRelativeTransform(RootTransform);

		const FVector Min = LocalBox.Min;
		const FVector Max = LocalBox.Max;
		for (int32 i = 0; i < 8; ++i)
		{
			const FVector Corner(
				(i & 1) ? Max.X : Min.X,
				(i & 2) ? Max.Y : Min.Y,
				(i & 4) ? Max.Z : Min.Z);
			Combined += MeshRel.TransformPosition(Corner);
		}
	}

	if (!Combined.IsValid) return;

	Trigger->SetRelativeLocation(Combined.GetCenter());
	Trigger->SetRelativeRotation(FRotator::ZeroRotator);
	Trigger->SetRelativeScale3D(FVector::OneVector);
	Trigger->SetBoxExtent(Combined.GetExtent() + TriggerMargin);
}

void AObstacles::BeginPlay()
{
	Super::BeginPlay();

	Candidates.Empty();
	Inside.Empty();

	//The real-shape check needs the meshes to have collision enabled for queries
	TArray<UStaticMeshComponent*> Meshes;
	GetComponents<UStaticMeshComponent>(Meshes);
	for (UStaticMeshComponent* Mesh : Meshes)
	{
		if (Mesh && Mesh->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		}
	}

	Trigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &AObstacles::OnBeginOverlap);
	Trigger->OnComponentEndOverlap.AddUniqueDynamic(this, &AObstacles::OnEndOverlap);
}

//Someone entered the broad-phase box
void AObstacles::OnBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this) return;

	int32& Count = Candidates.FindOrAdd(OtherActor);
	Count++;

	if (!GetWorldTimerManager().IsTimerActive(CheckTimer))
	{
		GetWorldTimerManager().SetTimer(CheckTimer, this, &AObstacles::CheckShape, CheckInterval, true);
	}

	//Check right now so we do not wait for the first timer tick
	CheckShape();
}

//Someone left the broad-phase box
void AObstacles::OnEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!OtherActor || OtherActor == this) return;

	int32* Count = Candidates.Find(OtherActor);
	if (!Count) return;

	(*Count)--;
	if (*Count > 0) return; //another component of the same actor is still inside the box

	Candidates.Remove(OtherActor);

	if (Inside.Remove(OtherActor) > 0)
	{
		RemoveEffect(OtherActor);
	}

	if (Candidates.Num() == 0)
	{
		GetWorldTimerManager().ClearTimer(CheckTimer);
	}
}

//Compare the candidates with the real shape of the meshes
void AObstacles::CheckShape()
{
	TArray<TWeakObjectPtr<AActor>> Keys;
	Candidates.GetKeys(Keys);

	for (const TWeakObjectPtr<AActor>& Key : Keys)
	{
		AActor* Other = Key.Get();
		if (!Other)
		{
			Candidates.Remove(Key);
			Inside.Remove(Key);
			continue;
		}

		const bool bTouching = IsTouchingMesh(Other);
		const bool bWasInside = Inside.Contains(Key);

		if (bTouching && !bWasInside)
		{
			Inside.Add(Key);
			ApplyEffect(Other);
		}
		else if (!bTouching && bWasInside)
		{
			Inside.Remove(Key);
			RemoveEffect(Other);
		}
	}

	if (Candidates.Num() == 0)
	{
		GetWorldTimerManager().ClearTimer(CheckTimer);
	}
}

//Traces against the real triangles of the meshes
bool AObstacles::IsTouchingMesh(AActor* Other) const
{
	if (!Other) return false;

	FVector Origin, Extent;
	Other->GetActorBounds(true, Origin, Extent);

	TArray<UStaticMeshComponent*> Meshes;
	GetComponents<UStaticMeshComponent>(Meshes);

	//true = trace against the real triangles (complex collision)
	FCollisionQueryParams Params(NAME_None, true);

	//Vertical traces (for floors): center and 4 corners of the other actor
	TArray<FVector> DownStarts;
	DownStarts.Add(Origin);
	DownStarts.Add(Origin + FVector(Extent.X, Extent.Y, 0.f));
	DownStarts.Add(Origin + FVector(-Extent.X, Extent.Y, 0.f));
	DownStarts.Add(Origin + FVector(Extent.X, -Extent.Y, 0.f));
	DownStarts.Add(Origin + FVector(-Extent.X, -Extent.Y, 0.f));

	//Horizontal traces (for walls): 8 directions from the center
	const float SideLength = FMath::Max(Extent.X, Extent.Y) + ContactTolerance;

	for (UStaticMeshComponent* Mesh : Meshes)
	{
		if (!Mesh || !Mesh->GetStaticMesh()) continue;
		if (Mesh->ComponentHasTag(TEXT("IgnoreTrigger"))) continue;

		FHitResult Hit;

		for (const FVector& P : DownStarts)
		{
			const FVector Start(P.X, P.Y, Origin.Z + Extent.Z);
			const FVector End(P.X, P.Y, Origin.Z - Extent.Z - ContactTolerance);
			if (Mesh->LineTraceComponent(Hit, Start, End, Params)) return true;
		}

		for (int32 i = 0; i < 8; ++i)
		{
			const FVector Dir = FRotator(0.f, i * 45.f, 0.f).Vector();
			if (Mesh->LineTraceComponent(Hit, Origin, Origin + Dir * SideLength, Params)) return true;
		}
	}

	return false;
}

void AObstacles::ApplyEffect(AActor* Other)
{
	if (!Other) return;

	//Check the type of obstacle and apply effect
	if (ObstacleType.MatchesTag(FGameplayTag::RequestGameplayTag(FName("Obstacle.Deadly"), false)))
	{
		KillPlayer(Other);
	}
	else if (ObstacleType.MatchesTag(FGameplayTag::RequestGameplayTag(FName("Obstacle.Slow"), false)))
	{
		SlowDownBus(Other);
	}
}

//Remove the slow when the actor leaves the real shape
void AObstacles::RemoveEffect(AActor* Other)
{
	if (!Other) return;
	if (!ObstacleType.MatchesTag(FGameplayTag::RequestGameplayTag(FName("Obstacle.Slow"), false))) return;

	if (USpeedModifierComponent* Speed = Other->FindComponentByClass<USpeedModifierComponent>())
	{
		Speed->SpeedMultiplier = 1.f;
	}
}

//Slow down speed
void AObstacles::SlowDownBus(AActor* Other)
{
	if (!Other) return;

	if (USpeedModifierComponent* Speed = Other->FindComponentByClass<USpeedModifierComponent>())
	{
		Speed->SpeedMultiplier = VelocityReduction;
	}
}

//Kill the player and restart the day
void AObstacles::KillPlayer(AActor* Other)
{
	if (!Other) return;

	if (APlaye* Player = Cast<APlaye>(Other))
	{
		Player->Die();
	}

	// Game Manager listens to the event
	OnDayRestartRequested.Broadcast(Other);
}