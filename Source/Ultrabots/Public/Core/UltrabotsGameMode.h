#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "UltrabotsGameMode.generated.h"

class AEnemyCommandCore;
class UMaterialInterface;

UENUM(BlueprintType)
enum class EPrototypeMissionState : uint8
{
    Active,
    Victory,
    Defeat
};

UENUM(BlueprintType)
enum class EBasePowerPriority : uint8
{
    Balanced,
    Net,
    Repair,
    Construction
};

UCLASS(Blueprintable)
class ULTRABOTS_API AUltrabotsGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AUltrabotsGameMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintPure, Category="Mission")
    EPrototypeMissionState GetMissionState() const { return MissionState; }

    UFUNCTION(BlueprintPure, Category="Mission")
    FText GetObjectiveText() const;

    UFUNCTION(BlueprintCallable, Category="Power|Base")
    void SetBasePowerPriority(EBasePowerPriority NewPriority);

    UFUNCTION(BlueprintPure, Category="Power|Base")
    EBasePowerPriority GetBasePowerPriority() const { return BasePowerPriority; }

    UFUNCTION(BlueprintPure, Category="Power|Base")
    float GetNetPowerAllocation() const { return NetPowerAllocation; }

    UFUNCTION(BlueprintPure, Category="Power|Base")
    float GetRepairPowerAllocation() const { return RepairPowerAllocation; }

    UFUNCTION(BlueprintPure, Category="Power|Base")
    float GetConstructionPowerAllocation() const { return ConstructionPowerAllocation; }

private:
    void BuildPrototypeArena();
    void DrawPowerVisualization();
    class AStaticMeshActor* SpawnBlock(const FVector& Location, const FVector& Scale, const FLinearColor& Color,
        UMaterialInterface* SurfaceMaterial = nullptr);

    TWeakObjectPtr<AEnemyCommandCore> EnemyCore;
    EPrototypeMissionState MissionState = EPrototypeMissionState::Active;
    float VisualizationTimer = 0.0f;
    EBasePowerPriority BasePowerPriority = EBasePowerPriority::Balanced;
    float NetPowerAllocation = 0.60f;
    float RepairPowerAllocation = 0.25f;
    float ConstructionPowerAllocation = 0.15f;
};
