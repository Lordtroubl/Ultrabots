#pragma once

#include "CoreMinimal.h"
#include "BuildSystem/BuildableActor.h"
#include "PowerConnector.generated.h"

class UPowerComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class ULTRABOTS_API APowerConnector : public ABuildableActor
{
    GENERATED_BODY()

public:
    APowerConnector();

    UFUNCTION(BlueprintCallable, Category="Power")
    void AssignComponentToNetwork(UPowerComponent* TargetComponent);

    UFUNCTION(BlueprintPure, Category="Power")
    UPowerComponent* GetPowerComponent() const { return Power; }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    TObjectPtr<UStaticMeshComponent> ConnectorMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    TObjectPtr<UPowerComponent> Power;
};
