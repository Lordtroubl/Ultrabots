#pragma once

#include "CoreMinimal.h"
#include "BuildSystem/BuildableActor.h"
#include "PowerBattery.generated.h"

class UPowerComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class ULTRABOTS_API APowerBattery : public ABuildableActor
{
    GENERATED_BODY()

public:
    APowerBattery();

    UFUNCTION(BlueprintPure, Category="Power")
    UPowerComponent* GetPowerComponent() const { return Power; }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    TObjectPtr<UStaticMeshComponent> BatteryMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    TObjectPtr<UPowerComponent> Power;
};
