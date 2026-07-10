#include "Power/PowerGridSubsystem.h"
#include "Power/PowerComponent.h"

void UPowerGridSubsystem::Tick(const float DeltaTime)
{
    RegisteredComponents.RemoveAll([](const TWeakObjectPtr<UPowerComponent>& Entry) { return !Entry.IsValid(); });

    TMap<FName, TArray<UPowerComponent*>> Grids;
    for (const TWeakObjectPtr<UPowerComponent>& Entry : RegisteredComponents)
    {
        if (UPowerComponent* Component = Entry.Get())
        {
            Grids.FindOrAdd(Component->GetGridId()).Add(Component);
        }
    }

    GridSnapshots.Reset();
    for (const TPair<FName, TArray<UPowerComponent*>>& Pair : Grids)
    {
        EvaluateGrid(Pair.Key, Pair.Value, DeltaTime);
    }
}

TStatId UPowerGridSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UPowerGridSubsystem, STATGROUP_Tickables);
}

void UPowerGridSubsystem::RegisterPowerComponent(UPowerComponent* Component)
{
    if (IsValid(Component)) RegisteredComponents.AddUnique(Component);
}

void UPowerGridSubsystem::UnregisterPowerComponent(UPowerComponent* Component)
{
    RegisteredComponents.Remove(Component);
}

bool UPowerGridSubsystem::GetGridData(const FName GridId, FPowerGridData& OutGridData) const
{
    if (const FPowerGridData* Found = GridSnapshots.Find(GridId))
    {
        OutGridData = *Found;
        return true;
    }
    return false;
}

void UPowerGridSubsystem::EvaluateGrid(const FName GridId, const TArray<UPowerComponent*>& GridComponents, const float DeltaTime)
{
    FPowerGridData Snapshot;
    Snapshot.GridId = GridId;

    TArray<UPowerComponent*> Consumers;
    TArray<UPowerComponent*> Batteries;
    float RawTransmissionCapacityMW = 0.0f;

    for (UPowerComponent* Component : GridComponents)
    {
        if (!Component->IsPowerEnabled()) continue;
        switch (Component->GetPowerRole())
        {
        case EPowerRole::Consumer:
            Consumers.Add(Component);
            Snapshot.RequestedPowerMW += Component->GetRequestedPowerMW();
            break;
        case EPowerRole::Generator:
            Snapshot.GeneratedPowerMW += Component->GetGeneratedPowerMW();
            break;
        case EPowerRole::Storage:
            Batteries.Add(Component);
            Snapshot.StoredEnergyMWh += Component->GetStoredEnergyMWh();
            break;
        case EPowerRole::Connector:
            RawTransmissionCapacityMW += Component->GetTransmissionCapacityMW();
            break;
        }
    }

    Snapshot.TransmissionCapacityMW = RawTransmissionCapacityMW;
    const float EffectiveCapacityMW = RawTransmissionCapacityMW > KINDA_SMALL_NUMBER
        ? RawTransmissionCapacityMW
        : TNumericLimits<float>::Max();
    const bool bOverloaded = Snapshot.RequestedPowerMW > EffectiveCapacityMW;
    float AvailablePowerMW = FMath::Min(Snapshot.GeneratedPowerMW, EffectiveCapacityMW);

    const float InitialDeficitMW = FMath::Max(0.0f, Snapshot.RequestedPowerMW - AvailablePowerMW);
    float RemainingDeficitMW = InitialDeficitMW;
    if (DeltaTime > KINDA_SMALL_NUMBER)
    {
        for (UPowerComponent* Battery : Batteries)
        {
            const float EnergyLimitedMW = Battery->GetStoredEnergyMWh() * 3600.0f / DeltaTime;
            const float DischargeMW = FMath::Min3(RemainingDeficitMW, Battery->GetMaxDischargeRateMW(), EnergyLimitedMW);
            const float RemovedEnergyMWh = DischargeMW * DeltaTime / 3600.0f;
            Battery->AddStoredEnergyMWh(-RemovedEnergyMWh);
            AvailablePowerMW += DischargeMW;
            RemainingDeficitMW -= DischargeMW;
            if (RemainingDeficitMW <= KINDA_SMALL_NUMBER) break;
        }
    }

    Consumers.Sort([](const UPowerComponent& A, const UPowerComponent& B)
    {
        return static_cast<uint8>(A.GetPriority()) < static_cast<uint8>(B.GetPriority());
    });

    float RemainingPowerMW = AvailablePowerMW;
    for (UPowerComponent* Consumer : Consumers)
    {
        const float DemandMW = Consumer->GetRequestedPowerMW();
        const float AllocationMW = FMath::Min(DemandMW, RemainingPowerMW);
        RemainingPowerMW -= AllocationMW;

        EPowerState ConsumerState = EPowerState::Stable;
        const float Ratio = DemandMW > KINDA_SMALL_NUMBER ? AllocationMW / DemandMW : 1.0f;
        if (bOverloaded) ConsumerState = EPowerState::Overloaded;
        else if (Ratio <= KINDA_SMALL_NUMBER) ConsumerState = EPowerState::Offline;
        else if (Ratio < 0.75f) ConsumerState = EPowerState::Underpowered;
        else if (Ratio < 0.999f) ConsumerState = EPowerState::Brownout;
        Consumer->ApplyGridAllocation(AllocationMW, ConsumerState);
        Snapshot.AllocatedPowerMW += AllocationMW;
    }

    const float SurplusMW = FMath::Max(0.0f, FMath::Min(Snapshot.GeneratedPowerMW, EffectiveCapacityMW) - Snapshot.RequestedPowerMW);
    float RemainingSurplusMW = SurplusMW;
    if (DeltaTime > KINDA_SMALL_NUMBER)
    {
        for (UPowerComponent* Battery : Batteries)
        {
            const float CapacityLimitedMW = (Battery->GetStorageCapacityMWh() - Battery->GetStoredEnergyMWh()) * 3600.0f / DeltaTime;
            const float ChargeMW = FMath::Min3(RemainingSurplusMW, Battery->GetMaxChargeRateMW(), CapacityLimitedMW);
            Battery->AddStoredEnergyMWh(ChargeMW * DeltaTime / 3600.0f);
            RemainingSurplusMW -= ChargeMW;
            if (RemainingSurplusMW <= KINDA_SMALL_NUMBER) break;
        }
    }

    Snapshot.StoredEnergyMWh = 0.0f;
    for (UPowerComponent* Battery : Batteries) Snapshot.StoredEnergyMWh += Battery->GetStoredEnergyMWh();
    Snapshot.SupplyRatio = Snapshot.RequestedPowerMW > KINDA_SMALL_NUMBER
        ? FMath::Clamp(Snapshot.AllocatedPowerMW / Snapshot.RequestedPowerMW, 0.0f, 1.0f)
        : (Snapshot.GeneratedPowerMW > 0.0f ? 1.0f : 0.0f);

    if (bOverloaded) Snapshot.State = EPowerState::Overloaded;
    else if (GridComponents.IsEmpty() || (Snapshot.GeneratedPowerMW <= 0.0f && Snapshot.StoredEnergyMWh <= 0.0f)) Snapshot.State = EPowerState::Offline;
    else if (Snapshot.SupplyRatio < 0.75f) Snapshot.State = EPowerState::Underpowered;
    else if (Snapshot.SupplyRatio < 0.999f) Snapshot.State = EPowerState::Brownout;
    else Snapshot.State = EPowerState::Stable;

    GridSnapshots.Add(GridId, Snapshot);
}
