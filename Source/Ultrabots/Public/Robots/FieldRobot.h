#pragma once

#include "CoreMinimal.h"
#include "Robots/RobotActor.h"
#include "FieldRobot.generated.h"

class UCameraComponent;
class UAudioComponent;
class APowerRelay;
class UPointLightComponent;
class USceneComponent;
class USpringArmComponent;
class UStaticMeshComponent;
struct FRobotSaveRecord;

UENUM(BlueprintType)
enum class EFieldRobotRole : uint8
{
    Bastion,
    Conduit,
    Wisp
};

UENUM(BlueprintType)
enum class EFieldRobotOrder : uint8
{
    Manual,
    HoldPosition,
    GoToPosition,
    Sentry,
    Patrol,
    Shadow,
    Engage,
    ReturnToBase
};

UENUM(BlueprintType)
enum class EFieldRobotSubsystem : uint8
{
    None,
    Helm,
    Sensors,
    Weapons,
    Communications,
    Targeting
};

/** Playable battlefield robot with grid draw, onboard battery, combat, and role abilities. */
UCLASS(Blueprintable)
class ULTRABOTS_API AFieldRobot : public ARobotActor
{
    GENERATED_BODY()

public:
    AFieldRobot();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        class AController* EventInstigator, AActor* DamageCauser) override;

    void ConfigureRobot(EFieldRobotRole NewRole, FName NewTeamGridId, int32 NewTeamId);
    void SetGridCoverage(bool bNewCovered);

    UFUNCTION(BlueprintCallable, Category="Robot|Combat")
    void FirePrimaryWeapon();

    UFUNCTION(BlueprintCallable, Category="Robot|Power")
    bool DeployRelay();

    UFUNCTION(BlueprintCallable, Category="Robot|Role")
    bool UseRoleAbility();

    UFUNCTION(BlueprintCallable, Category="Robot|Power")
    bool RecoverNearestRelay();

    UFUNCTION(BlueprintPure, Category="Robot|Power")
    bool HasCapturablePowerNode() const;

    UFUNCTION(BlueprintPure, Category="Robot|Power")
    bool IsStealingPowerNode() const { return bStealNodeInputHeld && NodeCaptureTarget.IsValid(); }

    UFUNCTION(BlueprintPure, Category="Robot|Power")
    float GetNodeCaptureProgress() const { return NodeCaptureProgress; }

    UFUNCTION(BlueprintPure, Category="Robot|Power")
    float GetNodeCaptureLockoutRemaining() const { return NodeCaptureLockoutRemaining; }

    UFUNCTION(BlueprintCallable, Category="Robot|Command")
    bool IssueOrder(EFieldRobotOrder NewOrder, FVector Destination, AFieldRobot* DestinationUnit = nullptr);

    UFUNCTION(BlueprintCallable, Category="Robot|AI")
    void SetAutonomousOrder(EFieldRobotOrder NewOrder, FVector Destination);

    UFUNCTION(BlueprintPure, Category="Robot")
    EFieldRobotRole GetRobotRole() const { return RobotRole; }

    UFUNCTION(BlueprintPure, Category="Robot")
    FText GetRoleDisplayName() const;

    UFUNCTION(BlueprintPure, Category="Robot|Command")
    FText GetOrderDisplayName() const;

    UFUNCTION(BlueprintPure, Category="Robot|Combat")
    FText GetWeaponDisplayName() const;

    UFUNCTION(BlueprintPure, Category="Robot")
    int32 GetTeamId() const { return TeamId; }

    UFUNCTION(BlueprintPure, Category="Robot|Power")
    FName GetTeamGridId() const { return TeamGridId; }

    UFUNCTION(BlueprintPure, Category="Robot|Power")
    bool HasGridCoverage() const { return bHasGridCoverage; }

    UFUNCTION(BlueprintPure, Category="Robot|Power")
    float GetBatteryRatio() const { return BatteryCapacityMWh > 0.0f ? BatteryEnergyMWh / BatteryCapacityMWh : 0.0f; }

    UFUNCTION(BlueprintPure, Category="Robot|Power")
    float GetOperatingPowerRatio() const { return OperatingPowerRatio; }

    UFUNCTION(BlueprintPure, Category="Robot|Combat")
    float GetHealthRatio() const { return MaximumHealth > 0.0f ? CurrentHealth / MaximumHealth : 0.0f; }

    UFUNCTION(BlueprintPure, Category="Robot|Power")
    int32 GetRelayCharges() const { return RelayCharges; }

    UFUNCTION(BlueprintPure, Category="Robot|Combat")
    int32 GetHeavyAmmo() const { return HeavyAmmo; }

    UFUNCTION(BlueprintPure, Category="Robot|Combat")
    float GetMissileLockProgress() const { return MissileLockProgress; }

    UFUNCTION(BlueprintPure, Category="Robot|Combat")
    bool HasMissileLock() const { return MissileLockTarget.IsValid() && MissileLockProgress >= 1.0f; }

    UFUNCTION(BlueprintPure, Category="Robot|Combat")
    AActor* GetMissileLockTarget() const { return MissileLockTarget.Get(); }

    UFUNCTION(BlueprintPure, Category="Robot|Role")
    int32 GetMineCharges() const { return MineCharges; }

    UFUNCTION(BlueprintPure, Category="Robot|Command")
    EFieldRobotOrder GetCurrentOrder() const { return CurrentOrder; }

    UFUNCTION(BlueprintPure, Category="Robot|Command")
    FVector GetOrderDestination() const { return OrderDestination; }

    UFUNCTION(BlueprintPure, Category="Robot|Command")
    bool CanReceiveRemoteOrders() const { return bHasGridCoverage && CommunicationsIntegrity > 0.2f; }

    UFUNCTION(BlueprintPure, Category="Robot|Damage")
    float GetHelmIntegrity() const { return HelmIntegrity; }

    UFUNCTION(BlueprintPure, Category="Robot|Damage")
    float GetSensorIntegrity() const { return SensorIntegrity; }

    UFUNCTION(BlueprintPure, Category="Robot|Damage")
    float GetWeaponsIntegrity() const { return WeaponsIntegrity; }

    UFUNCTION(BlueprintPure, Category="Robot|Damage")
    float GetCommunicationsIntegrity() const { return CommunicationsIntegrity; }

    UFUNCTION(BlueprintPure, Category="Robot|Damage")
    float GetTargetingIntegrity() const { return TargetingIntegrity; }

    UFUNCTION(BlueprintPure, Category="Robot|Damage")
    EFieldRobotSubsystem GetLastDamagedSubsystem() const { return LastDamagedSubsystem; }

    UFUNCTION(BlueprintPure, Category="Robot|Damage")
    float GetDamageFlashRatio() const { return FMath::Clamp(DamageFlashTimer / 0.7f, 0.0f, 1.0f); }

    UFUNCTION(BlueprintPure, Category="Robot|Damage")
    float GetLastDamageAmount() const { return LastDamageAmount; }

    UFUNCTION(BlueprintPure, Category="Robot|Damage")
    bool IsInRepairBay() const { return bInRepairBay; }

    UFUNCTION(BlueprintPure, Category="Robot|Combat")
    bool IsOperational() const { return CurrentHealth > 0.0f; }

    UFUNCTION(BlueprintPure, Category="Robot|Combat")
    UCameraComponent* GetRobotCamera() const { return RobotCamera; }

    void CaptureSaveRecord(FRobotSaveRecord& OutRecord) const;
    void RestoreSaveRecord(const FRobotSaveRecord& Record);

protected:
    void InputMoveForward(float Value);
    void InputMoveRight(float Value);
    void InputTurn(float Value);
    void InputLookUp(float Value);
    void InputFirePressed();
    void InputRoleAbility();
    void InputRecoverRelay();
    void InputStealNodePressed();
    void InputStealNodeReleased();
    void ApplyRoleConfiguration();
    void UpdateStatusLight();
    void TickAutomaticOperation(float DeltaSeconds);
    void MoveAutomaticallyToward(const FVector& Destination, float DeltaSeconds);
    AActor* FindAutomaticTarget(float SearchRadius) const;
    bool HasLineOfSightTo(const AActor* Target) const;
    void FireAtActor(AActor* Target);
    void UpdateBaseRepair(float DeltaSeconds);
    bool DeployMine();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> HeadMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> LeftPodMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> RightPodMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> LeftUpperArmMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> RightUpperArmMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> LeftForearmMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> RightForearmMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> LeftUpperLegMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> RightUpperLegMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> LeftLowerLegMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> RightLowerLegMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> LeftFootMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> RightFootMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> RearHousingMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> AuxiliaryLeftLegMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> AuxiliaryRightLegMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> TailBaseMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> TailMidMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UStaticMeshComponent> TailTipMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Visuals")
    TObjectPtr<UPointLightComponent> StatusLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Camera")
    TObjectPtr<UCameraComponent> RobotCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Combat")
    TObjectPtr<USceneComponent> Muzzle;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Audio")
    TObjectPtr<UAudioComponent> MovementAudio;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Audio")
    TObjectPtr<UAudioComponent> WeaponAudio;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category="Robot")
    EFieldRobotRole RobotRole = EFieldRobotRole::Bastion;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category="Robot")
    int32 TeamId = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Power")
    FName TeamGridId = TEXT("PlayerGrid");

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Power")
    float BatteryEnergyMWh = 0.02f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Robot|Power")
    float BatteryCapacityMWh = 0.02f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Power")
    float OperatingPowerRatio = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Power")
    bool bHasGridCoverage = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Robot|Power")
    float BaseDemandMW = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Robot|Power")
    float BatteryChargeRateMW = 1.5f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Robot|Movement")
    float MaximumMoveSpeed = 320.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Robot|Movement")
    float TurnRate = 80.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Robot|Combat")
    float MaximumHealth = 150.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Combat")
    float CurrentHealth = 150.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Robot|Combat")
    float WeaponDamage = 22.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Robot|Combat")
    float WeaponRange = 55000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Robot|Combat")
    float FireInterval = 0.3f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Power")
    int32 RelayCharges = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Combat")
    int32 HeavyAmmo = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Role")
    int32 MineCharges = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Command")
    EFieldRobotOrder CurrentOrder = EFieldRobotOrder::Manual;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Command")
    FVector OrderDestination = FVector::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Damage")
    float HelmIntegrity = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Damage")
    float SensorIntegrity = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Damage")
    float WeaponsIntegrity = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Damage")
    float CommunicationsIntegrity = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot|Damage")
    float TargetingIntegrity = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Damage")
    EFieldRobotSubsystem LastDamagedSubsystem = EFieldRobotSubsystem::None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot|Repair")
    bool bInRepairBay = false;

private:
    void ResetVisualConfiguration();
    void ConfigureBastionVisuals();
    void ConfigureConduitVisuals();
    void ConfigureWispVisuals();
    void UpdateLocomotionVisuals(float DeltaSeconds);
    void UpdateMissileLock(float DeltaSeconds);
    void UpdateNodeCapture(float DeltaSeconds);
    APowerRelay* FindNearestHostilePowerNode() const;
    AActor* FindMissileLockCandidate() const;
    bool LaunchConduitMissile(AActor* HomingTarget, const FVector& AimPoint,
        float MissileSpeed = 14000.0f, float DamageScale = 1.0f);
    void SetVisualPart(UStaticMeshComponent* Part, const FVector& Location, const FVector& Scale,
        const FRotator& Rotation = FRotator::ZeroRotator, bool bVisible = true);

    float MoveForwardInput = 0.0f;
    float MoveRightInput = 0.0f;
    float FireCooldown = 0.0f;
    float RelayCooldown = 0.0f;
    float WeaponPowerTimer = 0.0f;
    float SecondsSinceDamage = 0.0f;
    float RepairDelay = 0.0f;
    float PatrolPhase = 0.0f;
    float RelayConstructionProgress = 0.0f;
    float GaitPhase = 0.0f;
    float GaitBlend = 0.0f;
    float MissileLockProgress = 0.0f;
    float NodeCaptureProgress = 0.0f;
    float NodeCaptureDuration = 4.0f;
    float NodeCaptureRange = 1200.0f;
    float NodeCaptureLockoutRemaining = 0.0f;
    float DamageFlashTimer = 0.0f;
    float LastDamageAmount = 0.0f;
    float ObstacleAvoidanceTimer = 0.0f;
    float ObstacleAvoidanceSign = 1.0f;
    bool bMissileLockTonePlayed = false;
    bool bStealNodeInputHeld = false;
    FVector PreviousVisualLocation = FVector::ZeroVector;
    FVector RestingCameraLocation = FVector::ZeroVector;
    TWeakObjectPtr<AFieldRobot> OrderTargetUnit;
    TWeakObjectPtr<AActor> MissileLockTarget;
    TWeakObjectPtr<APowerRelay> NodeCaptureTarget;
    FName IsolatedGridId;
};
