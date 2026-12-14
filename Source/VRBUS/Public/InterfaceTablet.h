// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InterfaceTablet.generated.h"



/**
 *
 */
UCLASS()
class VRBUS_API UInterfaceTablet : public UUserWidget
{
	GENERATED_BODY()
public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tablet")
	int32 HowMany;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tablet")
	float ActualMoney;
	UFUNCTION(BlueprintCallable)
	void CerrarWidget();
	UFUNCTION(BlueprintCallable)
	void AbrirWidget();
	UFUNCTION(BlueprintCallable)
	void UnlockThing();
	UFUNCTION(BlueprintCallable)
	void HowManyChange(int Change);

	UFUNCTION(BlueprintCallable)
	void CambiarDinero(float NewMoney);

};
