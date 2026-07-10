#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Power/PowerTypes.h"
#include "PowerGridSubsystem.generated.h"

class UPowerComponent;

UCLASS()
class ULTRABOTS_API UPowerGridSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual bool IsTickableInEditor() const override { return false; }

    void RegisterPowerComponent(UPowerComponent* Component);
    void UnregisterPowerComponent(UPowerComponent* Component);

    UFUNCTION(BlueprintPure, Category="Power")
    bool GetGridData(FName GridId, FPowerGridData& OutGridData) const;

private:
    void EvaluateGrid(FName GridId, const TArray<UPowerComponent*>& GridComponents, float DeltaTime);

    TArray<TWeakObjectPtr<UPowerComponent>> RegisteredComponents;

    UPROPERTY(Transient)
    TMap<FName, FPowerGridData> GridSnapshots;
};
