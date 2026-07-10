#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PowerCoverageSubsystem.generated.h"

/** Resolves generator-to-relay reachability and applies spatial coverage to field robots. */
UCLASS()
class ULTRABOTS_API UPowerCoverageSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual bool IsTickableInEditor() const override { return false; }

private:
    void EvaluateCoverage();
    float UpdateAccumulator = 0.0f;
    float UpdateInterval = 0.12f;
};
