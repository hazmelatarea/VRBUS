#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InputCoreTypes.h"
#include "Controler.generated.h"

class APlaye;
class UCameraComponent;
class UMotionControllerComponent;
class APlayerController;
class UBusDriveControlComponent;
class UEnhancedInputComponent;
class UInputAction;
struct FInputActionValue;

UCLASS(ClassGroup = (VR), meta = (BlueprintSpawnableComponent))
class VRBUS_API UControler : public UActorComponent
{
	GENERATED_BODY()

public:
	UControler();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(BlueprintReadOnly, Category = "VR")
	APlaye* PlayerRef;

	UPROPERTY(BlueprintReadOnly, Category = "VR")
	UMotionControllerComponent* LeftController;

	UPROPERTY(BlueprintReadOnly, Category = "VR")
	UMotionControllerComponent* RightController;

	//Movement speed settings
	UPROPERTY(EditAnywhere, Category = "VR|Settings")
	float MoveSpeed = 200.f;

	//Camera speed rotation settings
	UPROPERTY(EditAnywhere, Category = "VR|Settings")
	float TurnSpeed = 90.f;

	//Joystick Dead Zone Settings
	UPROPERTY(EditAnywhere, Category = "VR|Settings")
	float Deadzone = 0.2f;

	//Interaction distance settings
	UPROPERTY(EditAnywhere, Category = "VR|Settings")
	float InteractionDistance = 300.f;

	/** Distance from the camera to the inferred driver-door point at which A can toggle the seat. */
	UPROPERTY(EditAnywhere, Category = "VR|Driver Seat", meta = (ClampMin = "0.0"))
	float DriverEntryRadius = 200.0f;

	/** Tuning offsets in bus-local centimeters. BP_Bus_old faces local +X. */
	UPROPERTY(EditAnywhere, Category = "VR|Driver Seat")
	float DriverDoorForwardOffset = 0.0f;

	UPROPERTY(EditAnywhere, Category = "VR|Driver Seat")
	float DriverDoorSideOffset = 35.0f;

	UPROPERTY(EditAnywhere, Category = "VR|Driver Seat")
	float DriverDoorViewHeight = 160.0f;

	UPROPERTY(EditAnywhere, Category = "VR|Driver Seat")
	float DriverSeatBackOffset = 55.0f;

	UPROPERTY(EditAnywhere, Category = "VR|Driver Seat")
	float DriverSeatViewHeightOffset = 55.0f;

	//Jump force settings
	UPROPERTY(EditAnywhere, Category = "VR|Settings")
	float JumpForce = 400.f;

	//Gravity settings for the jump
	UPROPERTY(EditAnywhere, Category = "VR|Settings")
	float Gravity = 980.f;

	// Keys 
	UPROPERTY(EditAnywhere, Category = "VR|Keys")
	FKey MoveXKey;

	UPROPERTY(EditAnywhere, Category = "VR|Keys")
	FKey MoveYKey;

	UPROPERTY(EditAnywhere, Category = "VR|Keys")
	FKey TurnXKey;

	UPROPERTY(EditAnywhere, Category = "VR|Keys")
	FKey InteractKey;

	UPROPERTY(EditAnywhere, Category = "VR|Keys")
	FKey LeftInteractKey;

	UPROPERTY(EditAnywhere, Category = "VR|Keys")
	FKey ExitDriveKey;

	UPROPERTY(EditAnywhere, Category = "VR|Keys")
	FKey DriverSeatToggleKey;

	UPROPERTY(EditAnywhere, Category = "VR|Keys")
	FKey DriverSeatToggleVRKey;

	UPROPERTY(EditAnywhere, Category = "VR|Keys")
	FKey JumpKey;

	void MovePlayer(float DeltaTime);
	void RotateView(float DeltaTime);
	void UpdateHandControl(UMotionControllerComponent* Hand, const FKey& TriggerKey,
		bool bLeftHand, bool& bWasPressed, TWeakObjectPtr<UBusDriveControlComponent>& ActiveBusControl);
	void TryBindEnhancedHandActions();
	void ToggleDriverSeatMode();
	bool FindNearbyDriverBus(AActor*& OutBus, FTransform& OutSeatView, FTransform& OutExitView) const;
	void OnLeftGrabPressed(const FInputActionValue& Value);
	void OnLeftGrabReleased(const FInputActionValue& Value);
	void OnRightGrabPressed(const FInputActionValue& Value);
	void OnRightGrabReleased(const FInputActionValue& Value);
	void ExitDriveMode();

	UFUNCTION(BlueprintCallable, Category = "VR")
	void Jump();
	void UpdateJump(float DeltaTime);

private:
	UPROPERTY()
	UCameraComponent* Camera;

	bool bTriggerWasPressed = false;
	bool bLeftTriggerWasPressed = false;
	bool bExitDriveWasPressed = false;
	bool bDriverSeatToggleWasPressed = false;
	TWeakObjectPtr<UBusDriveControlComponent> LeftActiveBusControl;
	TWeakObjectPtr<UBusDriveControlComponent> RightActiveBusControl;
	TWeakObjectPtr<UBusDriveControlComponent> DrivenBusControl;
	TWeakObjectPtr<UEnhancedInputComponent> BoundEnhancedInput;
	bool bLeftGrabActionDown = false;
	bool bRightGrabActionDown = false;

	bool bIsJumping = false;
	bool bJumpWasPressed = false;
	float VerticalVelocity = 0.f;
	float GroundZ = 0.f;

	APlayerController* GetPC() const;
};
