#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Power/PowerTypes.h"
#include "PowerComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPowerStateChangedSignature, EPowerState, OldState, EPowerState, NewState);

UCLASS(ClassGroup=(Ultrabots), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class ULTRABOTS_API UPowerComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPowerComponent();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    UFUNCTION(BlueprintCallable, Category="Power")
    void SetGridId(FName NewGridId);

    UFUNCTION(BlueprintCallable, Category="Power")
    void SetEnabled(bool bNewEnabled);

    UFUNCTION(BlueprintCallable, Category="Power")
    void SetRequestedPowerMW(float NewDemandMW);

    UFUNCTION(BlueprintCallable, Category="Power")
    void SetGeneratedPowerMW(float NewGenerationMW);

    UFUNCTION(BlueprintPure, Category="Power")
    FName GetGridId() const { return GridId; }

    UFUNCTION(BlueprintPure, Category="Power")
    EPowerRole GetPowerRole() const { return PowerRole; }

    UFUNCTION(BlueprintPure, Category="Power")
    EPowerState GetPowerState() const { return PowerState; }

    UFUNCTION(BlueprintPure, Category="Power")
    EPowerPriority GetPriority() const { return Priority; }

    UFUNCTION(BlueprintPure, Category="Power")
    float GetSupplyRatio() const { return SupplyRatio; }

    UFUNCTION(BlueprintPure, Category="Power")
    float GetRequestedPowerMW() const { return bEnabled ? RequestedPowerMW : 0.0f; }

    UFUNCTION(BlueprintPure, Category="Power")
    float GetGeneratedPowerMW() const { return bEnabled ? GeneratedPowerMW : 0.0f; }

    UFUNCTION(BlueprintPure, Category="Power")
    float GetStoredEnergyMWh() const { return StoredEnergyMWh; }

    UFUNCTION(BlueprintPure, Category="Power")
    float GetStorageCapacityMWh() const { return StorageCapacityMWh; }

    UFUNCTION(BlueprintPure, Category="Power")
    float GetMaxChargeRateMW() const { return MaxChargeRateMW; }

    UFUNCTION(BlueprintPure, Category="Power")
    float GetMaxDischargeRateMW() const { return MaxDischargeRateMW; }

    UFUNCTION(BlueprintPure, Category="Power")
    float GetTransmissionCapacityMW() const { return TransmissionCapacityMW; }

    bool IsPowerEnabled() const { return bEnabled; }
    void SetPowerRole(EPowerRole NewRole) { PowerRole = NewRole; }
    void ApplyGridAllocation(float NewAllocatedPowerMW, EPowerState NewState);
    float AddStoredEnergyMWh(float EnergyDeltaMWh);

    UPROPERTY(BlueprintAssignable, Category="Power")
    FPowerStateChangedSignature OnPowerStateChanged;

protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category="Power")
    FName GridId = TEXT("Main");

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Power")
    EPowerRole PowerRole = EPowerRole::Consumer;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Power")
    EPowerPriority Priority = EPowerPriority::Normal;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Power")
    bool bEnabled = true;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Power", meta=(ClampMin="0.0", EditCondition="PowerRole==EPowerRole::Consumer"))
    float RequestedPowerMW = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Power", meta=(ClampMin="0.0", EditCondition="PowerRole==EPowerRole::Generator"))
    float GeneratedPowerMW = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category="Power|Storage", meta=(ClampMin="0.0", EditCondition="PowerRole==EPowerRole::Storage"))
    float StoredEnergyMWh = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Power|Storage", meta=(ClampMin="0.0", EditCondition="PowerRole==EPowerRole::Storage"))
    float StorageCapacityMWh = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Power|Storage", meta=(ClampMin="0.0", EditCondition="PowerRole==EPowerRole::Storage"))
    float MaxChargeRateMW = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Power|Storage", meta=(ClampMin="0.0", EditCondition="PowerRole==EPowerRole::Storage"))
    float MaxDischargeRateMW = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Power|Connector", meta=(ClampMin="0.0", EditCondition="PowerRole==EPowerRole::Connector"))
    float TransmissionCapacityMW = 10.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    float AllocatedPowerMW = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    float SupplyRatio = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    EPowerState PowerState = EPowerState::Offline;
};
