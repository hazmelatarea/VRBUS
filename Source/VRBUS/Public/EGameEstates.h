#pragma once

#include "CoreMinimal.h"
#include "EGameEstates.generated.h"

UENUM(BlueprintType)
enum class EGameEstates : uint8
{
    Start,
    Preparation,
    Day,
    Night,
	Sleep
}; 