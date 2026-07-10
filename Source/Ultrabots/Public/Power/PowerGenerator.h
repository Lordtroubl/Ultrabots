#pragma once

#include "CoreMinimal.h"
#include "BuildSystem/BuildableActor.h"
#include "PowerGenerator.generated.h"

class UPowerComponent;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class ULTRABOTS_API APowerGenerator : public ABuildableActor
{
    GENERATED_BODY()

public:
    APowerGenerator();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category="Power")
    void SetOutputPercent(float NewOutputPercent);

    UFUNCTION(BlueprintCallable, Category="Power")
    void SetMaximumOutputMW(float NewMaximumOutputMW);

    UFUNCTION(BlueprintPure, Category="Power")
    UPowerComponent* GetPowerComponent() const { return Power; }

    UFUNCTION(BlueprintPure, Category="Power")
    float GetAvailableOutputMW() const { return MaximumOutputMW * OutputPercent; }

    UFUNCTION(BlueprintPure, Category="Power")
    float GetCoverageRadius() const { return CoverageRadius; }

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    TObjectPtr<UStaticMeshComponent> GeneratorMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    TObjectPtr<UPowerComponent> Power;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    TObjectPtr<UPointLightComponent> StatusLight;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Power", meta=(ClampMin="0.0"))
    float MaximumOutputMW = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category="Power", meta=(ClampMin="0.0", ClampMax="1.0"))
    float OutputPercent = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Power", meta=(ClampMin="100.0"))
    float CoverageRadius = 60000.0f;
};
