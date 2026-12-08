#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BusDriveControlComponent.generated.h"

class UPrimitiveComponent;
class UStaticMeshComponent;
class USceneComponent;

/** VR interaction and kinematic driving for the physical controls on BP_Bus_old. */
UCLASS(ClassGroup = (VR), meta = (BlueprintSpawnableComponent))
class VRBUS_API UBusDriveControlComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBusDriveControlComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	/** Starts a button press or a hand grab on the steering wheel. HandIndex is 0 for left, 1 for right. */
	bool BeginHandInteraction(USceneComponent* Hand, UPrimitiveComponent* HitComponent, int32 HandIndex);
	void UpdateHandInteraction(USceneComponent* Hand, int32 HandIndex);
	void EndHandInteraction(USceneComponent* Hand, int32 HandIndex);
	void SelectNeutral();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Speed")
	float MaxForwardSpeed = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Speed")
	float MaxReverseSpeed = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Speed")
	float Acceleration = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Speed")
	float BrakeDeceleration = 600.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bus Drive|Speed")
	float CurrentSpeed = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Steering")
	float MaxSteeringAngle = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Steering")
	float MaxYawRate = 35.0f;

	/** Steering axle in the wheel mesh's local coordinates. Adjust this if the imported wheel uses another axle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Steering")
	FVector SteeringAxisLocal = FVector(1.0f, 0.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Steering")
	float SteeringDeadSpeed = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Controls")
	FName ForwardButtonName = TEXT("Btn_DriveUp");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Controls")
	FName ReverseButtonName = TEXT("Btn_DriveDown");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Controls")
	FName NeutralButtonName = TEXT("Btn_DriveNeutral");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Controls")
	FName SteeringWheelName = TEXT("Steering_Wheel");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Controls")
	FVector ButtonPressDirectionLocal = FVector(0.0f, 0.0f, -1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bus Drive|Controls", meta = (ClampMin = "0.0"))
	float ButtonPressDistance = 1.5f;

private:
	enum class EDriveGear : uint8
	{
		Neutral,
		Forward,
		Reverse
	};

	struct FHandInteraction
	{
		TWeakObjectPtr<USceneComponent> Hand;
		TWeakObjectPtr<UPrimitiveComponent> Target;
		FVector OriginalRelativeLocation = FVector::ZeroVector;
	};

	TWeakObjectPtr<UStaticMeshComponent> ForwardButton;
	TWeakObjectPtr<UStaticMeshComponent> ReverseButton;
	TWeakObjectPtr<UStaticMeshComponent> NeutralButton;
	TWeakObjectPtr<UStaticMeshComponent> SteeringWheel;
	FHandInteraction HandInteractions[2];

	EDriveGear SelectedGear = EDriveGear::Neutral;
	int32 SteeringHandIndex = INDEX_NONE;
	FTransform SteeringBaseRelativeTransform;
	FVector PreviousWheelHandDirection = FVector::ZeroVector;
	float SteeringAngleDegrees = 0.0f;
	float SteeringGrabStartAngle = 0.0f;
	float SteeringGrabAccumulatedAngle = 0.0f;

	void FindAndConfigureControls();
	void ConfigureControlMesh(UStaticMeshComponent* Component);
	UStaticMeshComponent* FindMeshByName(const FName& ComponentName) const;
	FVector GetWheelHandDirection(USceneComponent* Hand) const;
	void UpdateSteeringFromHand(USceneComponent* Hand);
	void MoveBus(float DeltaTime);
};
