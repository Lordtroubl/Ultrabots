#include "Machines/MachineActor.h"
#include "Components/StaticMeshComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Items/ItemDefinitionDataAsset.h"
#include "Machines/RecipeDataAsset.h"
#include "Power/PowerComponent.h"
#include "Power/PowerTypes.h"

AMachineActor::AMachineActor()
{
    PrimaryActorTick.bCanEverTick = true;

    MachineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MachineMesh"));
    MachineMesh->SetupAttachment(RootComponent);

    Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
    Power = CreateDefaultSubobject<UPowerComponent>(TEXT("Power"));
    Power->SetPowerRole(EPowerRole::Consumer);
}

void AMachineActor::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!bMachineEnabled || !IsValid(ActiveRecipe))
    {
        Power->SetRequestedPowerMW(0.0f);
        SetStatus(bMachineEnabled ? EMachineStatus::Idle : EMachineStatus::Disabled);
        return;
    }

    Power->SetRequestedPowerMW(ActiveRecipe->RequiredPowerMW);
    const EPowerState PowerState = Power->GetPowerState();
    if (PowerState == EPowerState::Offline || Power->GetSupplyRatio() <= KINDA_SMALL_NUMBER)
    {
        SetStatus(EMachineStatus::NoPower);
        return;
    }
    if (PowerState == EPowerState::Overloaded)
    {
        SetStatus(EMachineStatus::Overloaded);
        return;
    }
    if (!Inventory->HasItems(ActiveRecipe->Inputs))
    {
        CurrentProgressSeconds = 0.0f;
        SetStatus(EMachineStatus::MissingInput);
        return;
    }
    if (!CanStoreOutputs())
    {
        SetStatus(EMachineStatus::OutputFull);
        return;
    }

    const float Efficiency = Power->GetSupplyRatio();
    CurrentProgressSeconds += DeltaSeconds * Efficiency;
    SetStatus(Efficiency < 0.999f ? EMachineStatus::Brownout : EMachineStatus::Working);

    if (CurrentProgressSeconds >= ActiveRecipe->ProcessingTimeSeconds)
    {
        Inventory->ConsumeItems(ActiveRecipe->Inputs);
        for (const FItemStack& Output : ActiveRecipe->Outputs)
        {
            if (Output.IsValid()) Inventory->AddItem(Output.Item, Output.Quantity);
        }
        CurrentProgressSeconds = FMath::Fmod(CurrentProgressSeconds, ActiveRecipe->ProcessingTimeSeconds);
    }
}

void AMachineActor::SetRecipe(URecipeDataAsset* NewRecipe)
{
    ActiveRecipe = NewRecipe;
    CurrentProgressSeconds = 0.0f;
}

void AMachineActor::SetMachineEnabled(const bool bNewEnabled)
{
    bMachineEnabled = bNewEnabled;
}

float AMachineActor::GetProgressNormalized() const
{
    return IsValid(ActiveRecipe) && ActiveRecipe->ProcessingTimeSeconds > 0.0f
        ? FMath::Clamp(CurrentProgressSeconds / ActiveRecipe->ProcessingTimeSeconds, 0.0f, 1.0f)
        : 0.0f;
}

bool AMachineActor::CanStoreOutputs() const
{
    if (!IsValid(ActiveRecipe)) return false;
    // The inventory remains authoritative. A later reservation API can make this exact for multi-stack outputs.
    return true;
}

void AMachineActor::SetStatus(const EMachineStatus NewStatus)
{
    if (Status != NewStatus)
    {
        const EMachineStatus OldStatus = Status;
        Status = NewStatus;
        OnMachineStatusChanged.Broadcast(OldStatus, Status);
    }
}
