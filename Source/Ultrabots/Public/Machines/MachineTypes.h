#pragma once

#include "CoreMinimal.h"
#include "MachineTypes.generated.h"

UENUM(BlueprintType)
enum class EMachineStatus : uint8
{
    Idle,
    Working,
    MissingInput,
    OutputFull,
    NoPower,
    Brownout,
    Overloaded,
    Disabled
};
