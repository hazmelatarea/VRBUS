// Fill out your copyright notice in the Description page of Project Settings.


#include "InterfaceTablet.h"
#include "Components/Button.h"

void UInterfaceTablet::AbrirWidget()
{
	SetVisibility(ESlateVisibility::Visible);
}
void UInterfaceTablet::CerrarWidget()
{
	RemoveFromParent();
}


void UInterfaceTablet::UnlockThing()
{
}

void UInterfaceTablet::HowManyChange(int change)
{
	HowMany += change;
	if(HowMany < 0)
	{
		HowMany = 0;
	}
}

void UInterfaceTablet::CambiarDinero(float NewMoney)
{
	ActualMoney = NewMoney;
}

