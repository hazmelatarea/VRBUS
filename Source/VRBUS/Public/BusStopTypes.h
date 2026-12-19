#pragma once

#include "CoreMinimal.h"
#include "BusStopTypes.generated.h"

UENUM(BlueprintType)
enum class EBusStopID : uint8
{
	A,
	B,
	C,
	D
};