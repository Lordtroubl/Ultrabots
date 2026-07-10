#pragma once

#include "CoreMinimal.h"
#include "PowerTypes.generated.h"

UENUM(BlueprintType)
enum class EPowerRole : uint8
{
    Consumer,
    Generator,
    Storage,
    Connector
};

UENUM(BlueprintType)
enum class EPowerState : uint8
{
    Offline,
    Stable,
    Underpowered,
    Overloaded,
    Brownout
};

UENUM(BlueprintType)
enum class EPowerPriority : uint8
{
    Critical,
    High,
    Normal,
    Low
};

USTRUCT(BlueprintType)
struct ULTRABOTS_API FPowerGridData
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    FName GridId = TEXT("Main");

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    float GeneratedPowerMW = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    float RequestedPowerMW = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    float AllocatedPowerMW = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    float TransmissionCapacityMW = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    float StoredEnergyMWh = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    float SupplyRatio = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    EPowerState State = EPowerState::Offline;
};
