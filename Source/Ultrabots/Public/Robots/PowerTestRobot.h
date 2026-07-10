#pragma once

#include "CoreMinimal.h"
#include "Power/PowerTypes.h"
#include "Robots/RobotActor.h"
#include "PowerTestRobot.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
    FRobotPowerTelemetrySignature,
    EPowerState, PowerState,
    float, SupplyRatio,
    float, EffectiveSpeed);

/**
 * The first playable Ultrabots robot and a visual power-grid probe.
 * It patrols a short route using the fraction of requested power allocated by the grid.
 */
UCLASS(Blueprintable)
class ULTRABOTS_API APowerTestRobot : public ARobotActor
{
    GENERATED_BODY()

public:
    APowerTestRobot();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category="Robot|Power Test")
    void SetTestEnabled(bool bEnabled);

    UFUNCTION(BlueprintCallable, Category="Robot|Power Test")
    void ResetPatrolOrigin();

    UFUNCTION(BlueprintPure, Category="Robot|Power Test")
    float GetEffectiveSpeed() const { return EffectiveSpeed; }

    UPROPERTY(BlueprintAssignable, Category="Robot|Power Test")
    FRobotPowerTelemetrySignature OnPowerTelemetry;

protected:
    void UpdatePowerVisuals(EPowerState NewPowerState, float SupplyRatio);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> HeadMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> LeftWheelMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> RightWheelMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> AntennaMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UPointLightComponent> StatusLight;

    /** Power requested while the robot is moving. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Robot|Power Test", meta=(ClampMin="0.01"))
    float ActivePowerDemandMW = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Robot|Power Test", meta=(ClampMin="0.0"))
    float MaximumMoveSpeed = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Robot|Power Test", meta=(ClampMin="0.0"))
    float PatrolDistance = 600.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Robot|Power Test")
    bool bTestEnabled = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Robot|Power Test")
    bool bAutoPatrol = true;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Power Test")
    float EffectiveSpeed = 0.0f;

private:
    FVector PatrolOrigin = FVector::ZeroVector;
    FVector PatrolAxis = FVector::ForwardVector;
    float PatrolDirection = 1.0f;
    float TelemetryTimer = 0.0f;
    EPowerState LastVisualState = EPowerState::Offline;
    float LastVisualSupplyRatio = -1.0f;
};
