#pragma once

#include "CoreMinimal.h"
#include "BuildSystem/BuildableActor.h"
#include "Machines/MachineTypes.h"
#include "MachineActor.generated.h"

class UInventoryComponent;
class UPowerComponent;
class URecipeDataAsset;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMachineStatusChangedSignature, EMachineStatus, OldStatus, EMachineStatus, NewStatus);

UCLASS(Blueprintable)
class ULTRABOTS_API AMachineActor : public ABuildableActor
{
    GENERATED_BODY()

public:
    AMachineActor();
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category="Machine")
    void SetRecipe(URecipeDataAsset* NewRecipe);

    UFUNCTION(BlueprintCallable, Category="Machine")
    void SetMachineEnabled(bool bNewEnabled);

    UFUNCTION(BlueprintPure, Category="Machine")
    float GetProgressNormalized() const;

    UPROPERTY(BlueprintAssignable, Category="Machine")
    FMachineStatusChangedSignature OnMachineStatusChanged;

protected:
    bool CanStoreOutputs() const;
    void SetStatus(EMachineStatus NewStatus);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Machine")
    TObjectPtr<UStaticMeshComponent> MachineMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Machine")
    TObjectPtr<UInventoryComponent> Inventory;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    TObjectPtr<UPowerComponent> Power;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category="Machine")
    TObjectPtr<URecipeDataAsset> ActiveRecipe;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Machine")
    EMachineStatus Status = EMachineStatus::Idle;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Machine")
    float CurrentProgressSeconds = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category="Machine")
    bool bMachineEnabled = true;
};
