#include "Power/PowerComponent.h"
#include "Power/PowerGridSubsystem.h"

UPowerComponent::UPowerComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UPowerComponent::BeginPlay()
{
    Super::BeginPlay();
    if (UWorld* World = GetWorld())
    {
        World->GetSubsystem<UPowerGridSubsystem>()->RegisterPowerComponent(this);
    }
}

void UPowerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        World->GetSubsystem<UPowerGridSubsystem>()->UnregisterPowerComponent(this);
    }
    Super::EndPlay(EndPlayReason);
}

void UPowerComponent::SetGridId(const FName NewGridId)
{
    GridId = NewGridId.IsNone() ? FName(TEXT("Main")) : NewGridId;
}

void UPowerComponent::SetEnabled(const bool bNewEnabled)
{
    bEnabled = bNewEnabled;
}

void UPowerComponent::SetRequestedPowerMW(const float NewDemandMW)
{
    RequestedPowerMW = FMath::Max(0.0f, NewDemandMW);
}

void UPowerComponent::SetGeneratedPowerMW(const float NewGenerationMW)
{
    GeneratedPowerMW = FMath::Max(0.0f, NewGenerationMW);
}

void UPowerComponent::ApplyGridAllocation(const float NewAllocatedPowerMW, const EPowerState NewState)
{
    AllocatedPowerMW = FMath::Max(0.0f, NewAllocatedPowerMW);
    SupplyRatio = RequestedPowerMW > KINDA_SMALL_NUMBER
        ? FMath::Clamp(AllocatedPowerMW / RequestedPowerMW, 0.0f, 1.0f)
        : (bEnabled ? 1.0f : 0.0f);

    if (PowerState != NewState)
    {
        const EPowerState OldState = PowerState;
        PowerState = NewState;
        OnPowerStateChanged.Broadcast(OldState, PowerState);
    }
}

float UPowerComponent::AddStoredEnergyMWh(const float EnergyDeltaMWh)
{
    const float PreviousEnergy = StoredEnergyMWh;
    StoredEnergyMWh = FMath::Clamp(StoredEnergyMWh + EnergyDeltaMWh, 0.0f, StorageCapacityMWh);
    return StoredEnergyMWh - PreviousEnergy;
}
