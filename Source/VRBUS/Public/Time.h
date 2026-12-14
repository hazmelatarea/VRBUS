#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Time.generated.h"

class ADirectionalLight;
class AGameManager;

UCLASS()
class VRBUS_API ATime : public AActor
{
	GENERATED_BODY()

public:
	
	ATime();

	
	virtual void Tick(float DeltaTime) override;

	// Called by the GameManager when it enters the Day state
	UFUNCTION(BlueprintCallable, Category = "Time")
	void StartDay();

	// Called by the GameManager when it enters the Preparation state (after sleeping)
	UFUNCTION(BlueprintCallable, Category = "Time")
	void SetDay();

	// Change the day length
	UFUNCTION(BlueprintCallable, Category = "Time")
	void SetDayDurationMinutes(float NewDurationMinutes);

	UFUNCTION(BlueprintPure, Category = "Time")
	float GetDayProgress() const { return DayProgress; }

protected:
	virtual void BeginPlay() override;

	// Updates the sun rotation and intensity based on the day progress (0..1)
	void UpdateSun();

	// Asks the BP_Sky_Sphere to update its colors from the sun position
	void RefreshSky();

	// Called when the day progress reaches 1 (night)
	void OnNightReached();

public:
	// Day length in real-time minutes
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time", meta = (ClampMin = "0.1"))
	float DayDurationMinutes = 15.0f;

	// Sun pitch at the beginning of the day (morning)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Sun")
	float MorningPitch = 0.0f;

	// Sun pitch at the end of the day (night)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Sun")
	float NightPitch = -200.0f;

	// Yaw of the sun
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Sun")
	float SunYaw = 0.0f;

	// Directional light used as the sun
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|References")
	ADirectionalLight* Sun = nullptr;

	// The BP_Sky_Sphere placed in the level
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|References")
	AActor* SkySphere = nullptr;

	// Reference to the GameManager
	UPROPERTY(BlueprintReadWrite, Category = "Time|References")
	AGameManager* GameManager = nullptr;

private:
	bool bDayRunning = false;

	// Time in seconds since the day started
	float ElapsedTime = 0.0f;

	// Normalized progress of the day (0 = morning, 1 = night)
	float DayProgress = 0.0f;

	// Intensity of the sun at noon
	float MaxSunIntensity = 10.0f;

	// Used to avoid refreshing the sky every single frame
	float SkyRefreshTimer = 0.0f;
};