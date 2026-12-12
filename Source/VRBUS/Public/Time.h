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
	// Sets default values for this actor's properties
	ATime();

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called by the GameManager when it enters the Day state
	UFUNCTION(BlueprintCallable, Category = "Time")
	void StartDay();

	// Called by the GameManager when it enters the Preparation state (after sleeping)
	UFUNCTION(BlueprintCallable, Category = "Time")
	void SetDay();


	UFUNCTION(BlueprintCallable, Category = "Time")
	void SetDayDurationMinutes(float NewDurationMinutes);

	UFUNCTION(BlueprintPure, Category = "Time")
	float GetDayProgress() const { return DayProgress; }

protected:

	virtual void BeginPlay() override;

	// Updates the sun rotation based on the current day progress (0..1)
	void UpdateSun();

	// Called when the day progress reaches 1 (night)
	void OnNightReached();

public:
	// Day length in real-time minutes (editable in editor and at runtime)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time", meta = (ClampMin = "0.1"))
	float DayDurationMinutes = 15.0f;

	// Sun pitch at the beginning of the day (morning, sun at the horizon)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Sun")
	float MorningPitch = 0.0f;

	// Sun pitch at the end of the day (night, sun below the opposite horizon)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Sun")
	float NightPitch = -180.0f;

	// Fixed yaw of the sun
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Sun")
	float SunYaw = 0.0f;

	// Directional light that represents the sun (assign it in the level)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|References")
	ADirectionalLight* Sun = nullptr;

	// Reference to the GameManager (assign it in the level or set it in code)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|References")
	AGameManager* GameManager = nullptr;

private:
	bool bDayRunning = false;

	// Elapsed time in seconds since the day started
	float ElapsedTime = 0.0f;

	// Normalized progress of the day (0 = morning, 1 = night)
	float DayProgress = 0.0f;
};