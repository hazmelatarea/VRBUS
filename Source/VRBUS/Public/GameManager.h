#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EGameEstates.h"
#include "GameManager.generated.h"

/**
 * 
 */
UCLASS()
class VRBUS_API AGameManager : public AGameModeBase
{
	GENERATED_BODY()
public:
	AGameManager();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameManager|Estado")
	EGameEstates ActualState;

	// Función principal que evalúa ActualState y ejecuta la función correspondiente
	UFUNCTION(BlueprintCallable, Category = "GameManager|Flujo")
	void ActiveActualState();

	// Función que avanza al siguiente estado y llama a ActiveActualState()
	UFUNCTION(BlueprintCallable, Category = "GameManager|Flujo")
	void EndActualState();

private:
	virtual void BeginPlay() override;

	// Funciones internas donde el GameManager decide qué activar/desactivar en cada fase
	void ActivateStart();
	void ActivatePreparation();
	void ActivateDay();
	void ActivateNight();
	void ActivateSleep();
};
