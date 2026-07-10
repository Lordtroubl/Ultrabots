#include "Robots/FieldRobot.h"
#include "SaveSystem/UltrabotsSaveGame.h"

#include "Camera/CameraComponent.h"
#include "Combat/CombatImpactEffect.h"
#include "Combat/EnemyCommandCore.h"
#include "Combat/EnemyTurret.h"
#include "Combat/FieldMine.h"
#include "Combat/FieldMissile.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/UltrabotsGameMode.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Power/PowerComponent.h"
#include "Power/PowerGenerator.h"
#include "Power/PowerRelay.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/ConstructorHelpers.h"

AFieldRobot::AFieldRobot()
{
    PrimaryActorTick.bCanEverTick = true;
    AutoPossessAI = EAutoPossessAI::Disabled;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

    if (CubeMesh.Succeeded())
    {
        RobotMesh->SetStaticMesh(CubeMesh.Object);
        RobotMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 74.0f));
        RobotMesh->SetRelativeScale3D(FVector(0.9f, 0.62f, 0.38f));
    }

    HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(RootComponent);
    HeadMesh->SetRelativeLocation(FVector(28.0f, 0.0f, 126.0f));
    HeadMesh->SetRelativeScale3D(FVector(0.35f, 0.42f, 0.24f));
    HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (CubeMesh.Succeeded()) HeadMesh->SetStaticMesh(CubeMesh.Object);

    LeftPodMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftPodMesh"));
    LeftPodMesh->SetupAttachment(RootComponent);
    LeftPodMesh->SetRelativeLocation(FVector(-8.0f, -72.0f, 78.0f));
    LeftPodMesh->SetRelativeScale3D(FVector(0.52f, 0.18f, 0.22f));
    LeftPodMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (CubeMesh.Succeeded()) LeftPodMesh->SetStaticMesh(CubeMesh.Object);

    RightPodMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightPodMesh"));
    RightPodMesh->SetupAttachment(RootComponent);
    RightPodMesh->SetRelativeLocation(FVector(-8.0f, 72.0f, 78.0f));
    RightPodMesh->SetRelativeScale3D(FVector(0.52f, 0.18f, 0.22f));
    RightPodMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (CubeMesh.Succeeded()) RightPodMesh->SetStaticMesh(CubeMesh.Object);

    auto CreateVisualMesh = [this](const FName Name, UStaticMesh* Mesh)
    {
        UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Component->SetupAttachment(RootComponent);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetStaticMesh(Mesh);
        return Component;
    };

    UStaticMesh* Cylinder = CylinderMesh.Succeeded() ? CylinderMesh.Object.Get() : CubeMesh.Object.Get();
    UStaticMesh* Cube = CubeMesh.Succeeded() ? CubeMesh.Object.Get() : nullptr;
    UStaticMesh* Sphere = SphereMesh.Succeeded() ? SphereMesh.Object.Get() : Cube;

    LeftUpperArmMesh = CreateVisualMesh(TEXT("LeftUpperArmMesh"), Cylinder);
    RightUpperArmMesh = CreateVisualMesh(TEXT("RightUpperArmMesh"), Cylinder);
    LeftForearmMesh = CreateVisualMesh(TEXT("LeftForearmMesh"), Cylinder);
    RightForearmMesh = CreateVisualMesh(TEXT("RightForearmMesh"), Cylinder);
    LeftUpperLegMesh = CreateVisualMesh(TEXT("LeftUpperLegMesh"), Cylinder);
    RightUpperLegMesh = CreateVisualMesh(TEXT("RightUpperLegMesh"), Cylinder);
    LeftLowerLegMesh = CreateVisualMesh(TEXT("LeftLowerLegMesh"), Cylinder);
    RightLowerLegMesh = CreateVisualMesh(TEXT("RightLowerLegMesh"), Cylinder);
    LeftFootMesh = CreateVisualMesh(TEXT("LeftFootMesh"), Cube);
    RightFootMesh = CreateVisualMesh(TEXT("RightFootMesh"), Cube);
    RearHousingMesh = CreateVisualMesh(TEXT("RearHousingMesh"), Sphere);
    AuxiliaryLeftLegMesh = CreateVisualMesh(TEXT("AuxiliaryLeftLegMesh"), Cylinder);
    AuxiliaryRightLegMesh = CreateVisualMesh(TEXT("AuxiliaryRightLegMesh"), Cylinder);
    TailBaseMesh = CreateVisualMesh(TEXT("TailBaseMesh"), Cylinder);
    TailMidMesh = CreateVisualMesh(TEXT("TailMidMesh"), Cylinder);
    TailTipMesh = CreateVisualMesh(TEXT("TailTipMesh"), Cube);

    StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
    StatusLight->SetupAttachment(HeadMesh);
    StatusLight->SetRelativeLocation(FVector(45.0f, 0.0f, 0.0f));
    StatusLight->SetIntensity(3500.0f);
    StatusLight->SetAttenuationRadius(380.0f);
    StatusLight->SetCastShadows(false);

    Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
    Muzzle->SetupAttachment(HeadMesh);
    Muzzle->SetRelativeLocation(FVector(58.0f, 0.0f, 0.0f));

    MovementAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("MovementAudio"));
    MovementAudio->SetupAttachment(RootComponent);
    MovementAudio->bAutoActivate = false;
    MovementAudio->bAllowSpatialization = true;
    MovementAudio->bOverrideAttenuation = true;
    MovementAudio->AttenuationOverrides.bAttenuate = true;
    MovementAudio->AttenuationOverrides.AttenuationShapeExtents = FVector(900.0f, 0.0f, 0.0f);
    MovementAudio->AttenuationOverrides.FalloffDistance = 5200.0f;

    WeaponAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("WeaponAudio"));
    WeaponAudio->SetupAttachment(Muzzle);
    WeaponAudio->bAutoActivate = false;
    WeaponAudio->bAllowSpatialization = true;
    WeaponAudio->bOverrideAttenuation = true;
    WeaponAudio->AttenuationOverrides.bAttenuate = true;
    WeaponAudio->AttenuationOverrides.AttenuationShapeExtents = FVector(1200.0f, 0.0f, 0.0f);
    WeaponAudio->AttenuationOverrides.FalloffDistance = 9000.0f;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 0.0f;
    CameraBoom->SetRelativeLocation(FVector(42.0f, 0.0f, 138.0f));
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bDoCollisionTest = false;
    CameraBoom->bEnableCameraLag = false;

    RobotCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("RobotCamera"));
    RobotCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    RobotCamera->bUsePawnControlRotation = false;
    RobotCamera->FieldOfView = 78.0f;

    Power->SetPowerRole(EPowerRole::Consumer);
}

void AFieldRobot::BeginPlay()
{
    Super::BeginPlay();
    IsolatedGridId = FName(*FString::Printf(TEXT("Isolated_%u"), GetUniqueID()));
    ApplyRoleConfiguration();
    PreviousVisualLocation = GetActorLocation();
    RestingCameraLocation = CameraBoom->GetRelativeLocation();
    CurrentHealth = MaximumHealth;
    BatteryEnergyMWh = BatteryCapacityMWh;
    Power->SetGridId(IsolatedGridId);
    Power->SetRequestedPowerMW(BaseDemandMW);
    UpdateStatusLight();
}

void AFieldRobot::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    FireCooldown = FMath::Max(0.0f, FireCooldown - DeltaSeconds);
    RelayCooldown = FMath::Max(0.0f, RelayCooldown - DeltaSeconds);
    NodeCaptureLockoutRemaining = FMath::Max(0.0f, NodeCaptureLockoutRemaining - DeltaSeconds);
    DamageFlashTimer = FMath::Max(0.0f, DamageFlashTimer - DeltaSeconds);
    ObstacleAvoidanceTimer = FMath::Max(0.0f, ObstacleAvoidanceTimer - DeltaSeconds);
    WeaponPowerTimer = FMath::Max(0.0f, WeaponPowerTimer - DeltaSeconds);
    SecondsSinceDamage += DeltaSeconds;
    if (!IsOperational()) return;

    const float InputMagnitude = FMath::Clamp(FVector2D(MoveForwardInput, MoveRightInput).Size(), 0.0f, 1.0f);
    const float WeaponDemandMW = WeaponPowerTimer > 0.0f
        ? (RobotRole == EFieldRobotRole::Bastion ? 4.5f : (RobotRole == EFieldRobotRole::Conduit ? 3.2f : 1.5f))
        : 0.0f;
    const float CurrentDemandMW = BaseDemandMW * (0.55f + InputMagnitude * 0.45f) + WeaponDemandMW;
    Power->SetRequestedPowerMW(CurrentDemandMW);

    if (bHasGridCoverage)
    {
        const EPowerState GridState = Power->GetPowerState();
        OperatingPowerRatio = GridState == EPowerState::Overloaded ? 0.0f : Power->GetSupplyRatio();
        if (OperatingPowerRatio > 0.75f)
        {
            BatteryEnergyMWh = FMath::Min(BatteryCapacityMWh,
                BatteryEnergyMWh + BatteryChargeRateMW * DeltaSeconds / 3600.0f);
        }
    }
    else
    {
        const float EnergyUsedMWh = CurrentDemandMW * DeltaSeconds / 3600.0f;
        BatteryEnergyMWh = FMath::Max(0.0f, BatteryEnergyMWh - EnergyUsedMWh);
        OperatingPowerRatio = BatteryEnergyMWh > KINDA_SMALL_NUMBER
            ? FMath::Clamp(GetBatteryRatio() * 2.5f, 0.25f, 1.0f)
            : 0.0f;
    }

    const bool bPlayerControlled = Controller && Controller->IsPlayerController();
    if (bPlayerControlled && CurrentOrder == EFieldRobotOrder::Manual && OperatingPowerRatio > 0.0f)
    {
        const FRotator ControlYaw(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
        const FVector Forward = FRotationMatrix(ControlYaw).GetUnitAxis(EAxis::X);
        const FVector Right = FRotationMatrix(ControlYaw).GetUnitAxis(EAxis::Y);
        FVector Direction = Forward * MoveForwardInput + Right * MoveRightInput;
        Direction = Direction.GetClampedToMaxSize(1.0f);
        if (!Direction.IsNearlyZero())
        {
            const FRotator DesiredRotation = Direction.Rotation();
            SetActorRotation(FMath::RInterpTo(GetActorRotation(), DesiredRotation, DeltaSeconds, 7.0f));
            FHitResult Hit;
            AddActorWorldOffset(Direction * MaximumMoveSpeed * HelmIntegrity * OperatingPowerRatio * DeltaSeconds, true, &Hit);
        }
    }
    else if (!bPlayerControlled || CurrentOrder != EFieldRobotOrder::Manual)
    {
        TickAutomaticOperation(DeltaSeconds);
    }

    UpdateLocomotionVisuals(DeltaSeconds);
    UpdateMissileLock(DeltaSeconds);
    UpdateNodeCapture(DeltaSeconds);
    UpdateBaseRepair(DeltaSeconds);
    UpdateStatusLight();
}

void AFieldRobot::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AFieldRobot::InputMoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AFieldRobot::InputMoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AFieldRobot::InputTurn);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AFieldRobot::InputLookUp);
    PlayerInputComponent->BindAction(TEXT("Fire"), IE_Pressed, this, &AFieldRobot::InputFirePressed);
    PlayerInputComponent->BindAction(TEXT("DeployRelay"), IE_Pressed, this, &AFieldRobot::InputRoleAbility);
    PlayerInputComponent->BindAction(TEXT("RecoverRelay"), IE_Pressed, this, &AFieldRobot::InputRecoverRelay);
    PlayerInputComponent->BindAction(TEXT("StealNode"), IE_Pressed, this, &AFieldRobot::InputStealNodePressed);
    PlayerInputComponent->BindAction(TEXT("StealNode"), IE_Released, this, &AFieldRobot::InputStealNodeReleased);
}

float AFieldRobot::TakeDamage(const float DamageAmount, const FDamageEvent& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    const bool bWasStealingPowerNode = IsStealingPowerNode();
    const bool bWasOperational = IsOperational();
    const float AppliedDamage = FMath::Max(0.0f, DamageAmount);
    CurrentHealth = FMath::Max(0.0f, CurrentHealth - AppliedDamage);
    LastDamageAmount = AppliedDamage;
    DamageFlashTimer = AppliedDamage > 0.0f ? 0.7f : DamageFlashTimer;
    SecondsSinceDamage = 0.0f;
    RepairDelay = 2.5f;
    if (bWasStealingPowerNode && AppliedDamage > 0.0f)
    {
        bStealNodeInputHeld = false;
        NodeCaptureTarget.Reset();
        NodeCaptureProgress = 0.0f;
        NodeCaptureLockoutRemaining = 10.0f;
    }

    const float SystemDamage = MaximumHealth > 0.0f ? AppliedDamage / MaximumHealth * 1.35f : 0.0f;
    switch (FMath::RandRange(0, 4))
    {
    case 0:
        LastDamagedSubsystem = EFieldRobotSubsystem::Helm;
        HelmIntegrity = FMath::Max(0.18f, HelmIntegrity - SystemDamage);
        break;
    case 1:
        LastDamagedSubsystem = EFieldRobotSubsystem::Sensors;
        SensorIntegrity = FMath::Max(0.12f, SensorIntegrity - SystemDamage);
        break;
    case 2:
        LastDamagedSubsystem = EFieldRobotSubsystem::Weapons;
        WeaponsIntegrity = FMath::Max(0.1f, WeaponsIntegrity - SystemDamage);
        break;
    case 3:
        LastDamagedSubsystem = EFieldRobotSubsystem::Communications;
        CommunicationsIntegrity = FMath::Max(0.0f, CommunicationsIntegrity - SystemDamage);
        break;
    default:
        LastDamagedSubsystem = EFieldRobotSubsystem::Targeting;
        TargetingIntegrity = FMath::Max(0.1f, TargetingIntegrity - SystemDamage);
        break;
    }

    if (AppliedDamage > 0.0f && Controller && Controller->IsPlayerController())
    {
        const bool bHeavyHit = AppliedDamage >= MaximumHealth * 0.2f;
        const TCHAR* HitSoundPath = bHeavyHit
            ? TEXT("/Game/Audio/Kenney/explosionCrunch_004.explosionCrunch_004")
            : (FMath::RandBool()
                ? TEXT("/Game/Audio/Kenney/impactMetal_002.impactMetal_002")
                : TEXT("/Game/Audio/Kenney/impactMetal_004.impactMetal_004"));
        if (USoundBase* HitSound = LoadObject<USoundBase>(nullptr, HitSoundPath))
        {
            UGameplayStatics::PlaySound2D(this, HitSound, bHeavyHit ? 0.72f : 0.48f,
                FMath::FRandRange(0.92f, 1.06f));
        }
    }
    if (CurrentHealth <= 0.0f && bWasOperational)
    {
        ACombatImpactEffect::SpawnEffect(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 80.0f),
            TeamId == 0 ? FLinearColor(0.1f, 0.72f, 1.0f) : FLinearColor(1.0f, 0.02f, 0.1f), 850.0f, true);
        Power->SetRequestedPowerMW(0.0f);
        StatusLight->SetLightColor(FLinearColor::Red);
        StatusLight->SetIntensity(600.0f);
        SetLifeSpan(1.5f);
    }
    return AppliedDamage;
}

void AFieldRobot::ConfigureRobot(const EFieldRobotRole NewRole, const FName NewTeamGridId, const int32 NewTeamId)
{
    RobotRole = NewRole;
    TeamGridId = NewTeamGridId;
    TeamId = NewTeamId;
    Power->SetGridId(TeamGridId);
}

void AFieldRobot::SetGridCoverage(const bool bNewCovered)
{
    if (bHasGridCoverage == bNewCovered) return;
    bHasGridCoverage = bNewCovered;
    Power->SetGridId(bHasGridCoverage ? TeamGridId : IsolatedGridId);
    if (Controller && Controller->IsPlayerController())
    {
        const TCHAR* SoundPath = bHasGridCoverage
            ? TEXT("/Game/Audio/Kenney/forceField_002.forceField_002")
            : TEXT("/Game/Audio/Kenney/lowFrequency_explosion_001.lowFrequency_explosion_001");
        if (USoundBase* LinkSound = LoadObject<USoundBase>(nullptr, SoundPath))
            UGameplayStatics::PlaySound2D(this, LinkSound, 0.35f);
    }
}

void AFieldRobot::FirePrimaryWeapon()
{
    if (FireCooldown > 0.0f || OperatingPowerRatio < 0.2f || !IsOperational() || !RobotCamera) return;
    if (RobotRole == EFieldRobotRole::Conduit)
    {
        if (HeavyAmmo <= 0 || !HasMissileLock()) return;
        AActor* LockedTarget = MissileLockTarget.Get();
        FVector TargetCenter = LockedTarget->GetActorLocation();
        FVector TargetExtent;
        LockedTarget->GetActorBounds(false, TargetCenter, TargetExtent);
        if (!LaunchConduitMissile(LockedTarget, TargetCenter)) return;
        if (WeaponAudio) { WeaponAudio->Stop(); WeaponAudio->Play(); }
        FireCooldown = FireInterval / FMath::Max(0.35f, OperatingPowerRatio * WeaponsIntegrity);
        WeaponPowerTimer = 0.75f;
        --HeavyAmmo;
        return;
    }

    FireCooldown = FireInterval / FMath::Max(0.35f, OperatingPowerRatio * WeaponsIntegrity);
    WeaponPowerTimer = 0.35f;
    if (WeaponAudio) { WeaponAudio->Stop(); WeaponAudio->Play(); }

    const FVector Start = RobotCamera->GetComponentLocation();
    const float SpreadRadians = FMath::DegreesToRadians((1.0f - TargetingIntegrity) * 5.5f);
    const FVector ShotDirection = FMath::VRandCone(RobotCamera->GetForwardVector(), SpreadRadians);
    const FVector End = Start + ShotDirection * WeaponRange;
    FHitResult Hit;
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RobotWeapon), true, this);
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams);
    const FVector BeamEnd = bHit ? Hit.ImpactPoint : End;
    DrawDebugLine(GetWorld(), Muzzle->GetComponentLocation(), BeamEnd,
        FColor(0, 220, 255), false, 0.09f, 0, 4.0f);

    if (bHit && IsValid(Hit.GetActor()))
    {
        const FLinearColor ImpactColor = RobotRole == EFieldRobotRole::Bastion
            ? FLinearColor(0.0f, 0.72f, 1.0f) : FLinearColor(0.32f, 0.18f, 1.0f);
        ACombatImpactEffect::SpawnEffect(GetWorld(), Hit.ImpactPoint, ImpactColor,
            RobotRole == EFieldRobotRole::Bastion ? 320.0f : 180.0f);
        if (const AFieldRobot* OtherRobot = Cast<AFieldRobot>(Hit.GetActor()))
        {
            if (OtherRobot->GetTeamId() == TeamId) return;
        }
        const float DistanceRatio = FVector::Distance(Start, Hit.ImpactPoint) / WeaponRange;
        const float DistanceFalloff = RobotRole == EFieldRobotRole::Bastion ? FMath::Lerp(1.0f, 0.55f, DistanceRatio) : 1.0f;
        UGameplayStatics::ApplyDamage(Hit.GetActor(), WeaponDamage * OperatingPowerRatio * WeaponsIntegrity * DistanceFalloff,
            GetController(), this, UDamageType::StaticClass());
    }
}

bool AFieldRobot::DeployRelay()
{
    if (RobotRole != EFieldRobotRole::Conduit || RelayCharges <= 0 || RelayCooldown > 0.0f || !IsOperational()) return false;
    const FVector SpawnLocation = GetActorLocation() - GetActorForwardVector() * 145.0f;
    const FTransform SpawnTransform(FRotator::ZeroRotator, FVector(SpawnLocation.X, SpawnLocation.Y, 0.0f));
    APowerRelay* Relay = GetWorld()->SpawnActorDeferred<APowerRelay>(APowerRelay::StaticClass(), SpawnTransform, this, nullptr,
        ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
    if (!Relay) return false;
    Relay->ConfigureRelay(TeamGridId, TeamId);
    UGameplayStatics::FinishSpawningActor(Relay, SpawnTransform);
    --RelayCharges;
    RelayCooldown = 1.0f;
    return true;
}

bool AFieldRobot::DeployMine()
{
    if (RobotRole != EFieldRobotRole::Wisp || MineCharges <= 0 || RelayCooldown > 0.0f || !IsOperational()) return false;
    const FVector SpawnLocation = GetActorLocation() - GetActorForwardVector() * 110.0f;
    AFieldMine* Mine = GetWorld()->SpawnActor<AFieldMine>(AFieldMine::StaticClass(),
        FVector(SpawnLocation.X, SpawnLocation.Y, 2.0f), FRotator::ZeroRotator);
    if (!Mine) return false;
    Mine->ConfigureMine(TeamId);
    --MineCharges;
    RelayCooldown = 0.8f;
    return true;
}

bool AFieldRobot::UseRoleAbility()
{
    if (RobotRole == EFieldRobotRole::Conduit) return DeployRelay();
    if (RobotRole == EFieldRobotRole::Wisp) return DeployMine();
    return false;
}

bool AFieldRobot::RecoverNearestRelay()
{
    if (RobotRole != EFieldRobotRole::Conduit || RelayCooldown > 0.0f) return false;
    APowerRelay* Closest = nullptr;
    float ClosestDistanceSquared = FMath::Square(360.0f);
    for (TActorIterator<APowerRelay> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() != TeamId) continue;
        const float DistanceSquared = FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation());
        if (DistanceSquared < ClosestDistanceSquared)
        {
            ClosestDistanceSquared = DistanceSquared;
            Closest = *It;
        }
    }
    if (!Closest) return false;
    Closest->Destroy();
    ++RelayCharges;
    RelayCooldown = 1.0f;
    return true;
}

APowerRelay* AFieldRobot::FindNearestHostilePowerNode() const
{
    if (RobotRole != EFieldRobotRole::Conduit || !GetWorld()) return nullptr;
    APowerRelay* Closest = nullptr;
    float ClosestDistanceSquared = FMath::Square(NodeCaptureRange);
    for (TActorIterator<APowerRelay> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() == TeamId) continue;
        const float DistanceSquared = FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation());
        if (DistanceSquared <= ClosestDistanceSquared)
        {
            ClosestDistanceSquared = DistanceSquared;
            Closest = *It;
        }
    }
    return Closest;
}

bool AFieldRobot::HasCapturablePowerNode() const
{
    return FindNearestHostilePowerNode() != nullptr;
}

void AFieldRobot::UpdateNodeCapture(const float DeltaSeconds)
{
    if (!bStealNodeInputHeld || !Controller || !Controller->IsPlayerController()
        || RobotRole != EFieldRobotRole::Conduit || OperatingPowerRatio < 0.2f
        || NodeCaptureLockoutRemaining > 0.0f)
    {
        NodeCaptureTarget.Reset();
        NodeCaptureProgress = 0.0f;
        return;
    }

    APowerRelay* Candidate = FindNearestHostilePowerNode();
    if (!Candidate)
    {
        NodeCaptureTarget.Reset();
        NodeCaptureProgress = 0.0f;
        return;
    }
    if (NodeCaptureTarget.Get() != Candidate)
    {
        NodeCaptureTarget = Candidate;
        NodeCaptureProgress = 0.0f;
    }

    const float CaptureRate = FMath::Clamp(CommunicationsIntegrity, 0.35f, 1.0f) / NodeCaptureDuration;
    NodeCaptureProgress = FMath::Min(1.0f, NodeCaptureProgress + CaptureRate * DeltaSeconds);
    if (NodeCaptureProgress < 1.0f) return;

    Candidate->ConfigureRelay(TeamGridId, TeamId);
    Candidate->SetRelayPowered(false);
    if (USoundBase* CaptureSound = LoadObject<USoundBase>(nullptr,
        TEXT("/Game/Audio/Kenney/forceField_004.forceField_004")))
    {
        UGameplayStatics::PlaySound2D(this, CaptureSound, 0.62f, 0.88f);
    }
    NodeCaptureTarget.Reset();
    NodeCaptureProgress = 0.0f;
    bStealNodeInputHeld = false;
}

bool AFieldRobot::IssueOrder(const EFieldRobotOrder NewOrder, const FVector Destination, AFieldRobot* DestinationUnit)
{
    if (!IsOperational()) return false;
    if (NewOrder != EFieldRobotOrder::Manual && !CanReceiveRemoteOrders()) return false;
    CurrentOrder = NewOrder;
    OrderDestination = Destination;
    OrderTargetUnit = DestinationUnit;
    return true;
}

void AFieldRobot::SetAutonomousOrder(const EFieldRobotOrder NewOrder, const FVector Destination)
{
    CurrentOrder = NewOrder;
    OrderDestination = Destination;
    OrderTargetUnit.Reset();
}

void AFieldRobot::CaptureSaveRecord(FRobotSaveRecord& OutRecord) const
{
    OutRecord.Role = static_cast<uint8>(RobotRole);
    OutRecord.TeamId = TeamId;
    OutRecord.Transform = GetActorTransform();
    OutRecord.Health = CurrentHealth;
    OutRecord.BatteryEnergyMWh = BatteryEnergyMWh;
    OutRecord.RelayCharges = RelayCharges;
    OutRecord.HeavyAmmo = HeavyAmmo;
    OutRecord.MineCharges = MineCharges;
    OutRecord.Order = static_cast<uint8>(CurrentOrder);
    OutRecord.OrderDestination = OrderDestination;
    OutRecord.HelmIntegrity = HelmIntegrity;
    OutRecord.SensorIntegrity = SensorIntegrity;
    OutRecord.WeaponsIntegrity = WeaponsIntegrity;
    OutRecord.CommunicationsIntegrity = CommunicationsIntegrity;
    OutRecord.TargetingIntegrity = TargetingIntegrity;
}

void AFieldRobot::RestoreSaveRecord(const FRobotSaveRecord& Record)
{
    SetActorTransform(Record.Transform, false, nullptr, ETeleportType::TeleportPhysics);
    CurrentHealth = FMath::Clamp(Record.Health, 0.0f, MaximumHealth);
    BatteryEnergyMWh = FMath::Clamp(Record.BatteryEnergyMWh, 0.0f, BatteryCapacityMWh);
    RelayCharges = FMath::Max(0, Record.RelayCharges);
    HeavyAmmo = FMath::Max(0, Record.HeavyAmmo);
    MineCharges = FMath::Max(0, Record.MineCharges);
    CurrentOrder = static_cast<EFieldRobotOrder>(Record.Order);
    OrderDestination = Record.OrderDestination;
    OrderTargetUnit.Reset();
    HelmIntegrity = FMath::Clamp(Record.HelmIntegrity, 0.0f, 1.0f);
    SensorIntegrity = FMath::Clamp(Record.SensorIntegrity, 0.0f, 1.0f);
    WeaponsIntegrity = FMath::Clamp(Record.WeaponsIntegrity, 0.0f, 1.0f);
    CommunicationsIntegrity = FMath::Clamp(Record.CommunicationsIntegrity, 0.0f, 1.0f);
    TargetingIntegrity = FMath::Clamp(Record.TargetingIntegrity, 0.0f, 1.0f);
    PreviousVisualLocation = GetActorLocation();
    UpdateStatusLight();
}

FText AFieldRobot::GetRoleDisplayName() const
{
    switch (RobotRole)
    {
    case EFieldRobotRole::Bastion: return NSLOCTEXT("Ultrabots", "BastionRole", "BASTION // Assault");
    case EFieldRobotRole::Conduit: return NSLOCTEXT("Ultrabots", "ConduitRole", "CONDUIT // Grid Engineer");
    case EFieldRobotRole::Wisp: return NSLOCTEXT("Ultrabots", "WispRole", "WISP // Recon");
    default: return FText::GetEmpty();
    }
}

FText AFieldRobot::GetOrderDisplayName() const
{
    switch (CurrentOrder)
    {
    case EFieldRobotOrder::Manual: return NSLOCTEXT("Ultrabots", "ManualOrder", "MANUAL CONTROL");
    case EFieldRobotOrder::HoldPosition: return NSLOCTEXT("Ultrabots", "HoldOrder", "HOLD POSITION");
    case EFieldRobotOrder::GoToPosition: return NSLOCTEXT("Ultrabots", "GoToOrder", "GO TO POSITION");
    case EFieldRobotOrder::Sentry: return NSLOCTEXT("Ultrabots", "SentryOrder", "SENTRY");
    case EFieldRobotOrder::Patrol: return NSLOCTEXT("Ultrabots", "PatrolOrder", "PATROL / ENGAGE");
    case EFieldRobotOrder::Shadow: return NSLOCTEXT("Ultrabots", "ShadowOrder", "SHADOW");
    case EFieldRobotOrder::Engage: return NSLOCTEXT("Ultrabots", "EngageOrder", "ENGAGE");
    case EFieldRobotOrder::ReturnToBase: return NSLOCTEXT("Ultrabots", "ReturnOrder", "RETURN TO BASE");
    default: return FText::GetEmpty();
    }
}

FText AFieldRobot::GetWeaponDisplayName() const
{
    switch (RobotRole)
    {
    case EFieldRobotRole::Bastion: return NSLOCTEXT("Ultrabots", "ArcLance", "ARC-LANCE PLASMA");
    case EFieldRobotRole::Conduit: return NSLOCTEXT("Ultrabots", "SiegeMissile", "LOCK-ON SIEGE MISSILE");
    case EFieldRobotRole::Wisp: return NSLOCTEXT("Ultrabots", "PulseCannon", "LIGHT PULSE CANNON");
    default: return FText::GetEmpty();
    }
}

void AFieldRobot::InputMoveForward(const float Value)
{
    if (FMath::Abs(Value) > 0.08f && CurrentOrder != EFieldRobotOrder::Manual)
        IssueOrder(EFieldRobotOrder::Manual, GetActorLocation());
    MoveForwardInput = Value;
}

void AFieldRobot::InputMoveRight(const float Value)
{
    if (FMath::Abs(Value) > 0.08f && CurrentOrder != EFieldRobotOrder::Manual)
        IssueOrder(EFieldRobotOrder::Manual, GetActorLocation());
    MoveRightInput = Value;
}
void AFieldRobot::InputTurn(const float Value) { AddControllerYawInput(Value); }
void AFieldRobot::InputLookUp(const float Value) { AddControllerPitchInput(Value); }
void AFieldRobot::InputFirePressed() { FirePrimaryWeapon(); }
void AFieldRobot::InputRoleAbility() { UseRoleAbility(); }
void AFieldRobot::InputRecoverRelay() { RecoverNearestRelay(); }
void AFieldRobot::InputStealNodePressed()
{
    if (NodeCaptureLockoutRemaining <= 0.0f) bStealNodeInputHeld = true;
}
void AFieldRobot::InputStealNodeReleased()
{
    bStealNodeInputHeld = false;
    NodeCaptureTarget.Reset();
    NodeCaptureProgress = 0.0f;
}

void AFieldRobot::ApplyRoleConfiguration()
{
    ResetVisualConfiguration();
    FLinearColor ChassisColor(0.04f, 0.32f, 0.48f);
    const TCHAR* ChassisMaterialPath = TEXT("/Game/Art/Materials/M_PC_ConcreteGray.M_PC_ConcreteGray");
    const TCHAR* ArmorMaterialPath = TEXT("/Game/Art/Materials/M_MetallicFloor.M_MetallicFloor");
    switch (RobotRole)
    {
    case EFieldRobotRole::Bastion:
        MaximumMoveSpeed = 1333.0f; MaximumHealth = 240.0f; BaseDemandMW = 4.0f;
        BatteryCapacityMWh = 0.055f; BatteryChargeRateMW = 2.0f; WeaponDamage = 68.0f; FireInterval = 2.5f;
        ChassisColor = FLinearColor(0.04f, 0.32f, 0.48f);
        ConfigureBastionVisuals();
        break;
    case EFieldRobotRole::Conduit:
        MaximumMoveSpeed = 833.0f; MaximumHealth = 155.0f; BaseDemandMW = 2.4f;
        BatteryCapacityMWh = 0.08f; BatteryChargeRateMW = 1.8f; WeaponDamage = 145.0f; FireInterval = 5.5f;
        WeaponRange = 150000.0f;
        RelayCharges = 6; HeavyAmmo = 6; ChassisColor = FLinearColor(0.03f, 0.48f, 0.42f);
        ChassisMaterialPath = TEXT("/Game/Art/Materials/M_PC_ChampagneGold.M_PC_ChampagneGold");
        ArmorMaterialPath = TEXT("/Game/Art/Materials/M_PC_ConcreteGray.M_PC_ConcreteGray");
        ConfigureConduitVisuals();
        break;
    case EFieldRobotRole::Wisp:
        MaximumMoveSpeed = 2000.0f; MaximumHealth = 95.0f; BaseDemandMW = 1.4f;
        BatteryCapacityMWh = 0.12f; BatteryChargeRateMW = 1.2f; WeaponDamage = 18.0f; FireInterval = 0.42f;
        MineCharges = 6; ChassisColor = FLinearColor(0.18f, 0.2f, 0.62f);
        ChassisMaterialPath = TEXT("/Game/Art/Materials/M_PC_BronzeBrown.M_PC_BronzeBrown");
        ArmorMaterialPath = TEXT("/Game/Art/Materials/M_MetallicFloor.M_MetallicFloor");
        ConfigureWispVisuals();
        break;
    }

    if (TeamId != 0)
    {
        ChassisMaterialPath = TEXT("/Game/Art/Materials/M_PC_BronzeBrown.M_PC_BronzeBrown");
        ArmorMaterialPath = TEXT("/Game/Art/Materials/M_MetallicFloor.M_MetallicFloor");
    }

    if (UMaterialInterface* ChassisMaterial = LoadObject<UMaterialInterface>(nullptr, ChassisMaterialPath))
    {
        for (UStaticMeshComponent* Mesh : {
            RobotMesh.Get(), LeftUpperArmMesh.Get(), RightUpperArmMesh.Get(), LeftForearmMesh.Get(), RightForearmMesh.Get(),
            LeftUpperLegMesh.Get(), RightUpperLegMesh.Get(), LeftLowerLegMesh.Get(), RightLowerLegMesh.Get(),
            LeftFootMesh.Get(), RightFootMesh.Get(), RearHousingMesh.Get(), AuxiliaryLeftLegMesh.Get(),
            AuxiliaryRightLegMesh.Get(), TailBaseMesh.Get(), TailMidMesh.Get() })
        {
            if (Mesh) Mesh->SetMaterial(0, ChassisMaterial);
        }
    }

    // A second surface family breaks up the silhouette into readable armor and mechanical layers.
    // These role skins retain the original-inspired forms while giving the fleet a modern manufactured finish.
    if (UMaterialInterface* ArmorMaterial = LoadObject<UMaterialInterface>(nullptr, ArmorMaterialPath))
    {
        for (UStaticMeshComponent* Mesh : {
            LeftForearmMesh.Get(), RightForearmMesh.Get(),
            LeftLowerLegMesh.Get(), RightLowerLegMesh.Get(), LeftFootMesh.Get(), RightFootMesh.Get(),
            AuxiliaryLeftLegMesh.Get(), AuxiliaryRightLegMesh.Get() })
        {
            if (Mesh) Mesh->SetMaterial(0, ArmorMaterial);
        }
    }

    const TCHAR* MovementSoundPath = TEXT("/Game/Audio/Kenney/spaceEngineLarge_000.spaceEngineLarge_000");
    const TCHAR* WeaponSoundPath = TEXT("/Game/Audio/Kenney/laserLarge_002.laserLarge_002");
    if (RobotRole == EFieldRobotRole::Conduit)
    {
        MovementSoundPath = TEXT("/Game/Audio/Kenney/engineCircular_000.engineCircular_000");
        WeaponSoundPath = TEXT("/Game/Audio/Kenney/thrusterFire_000.thrusterFire_000");
    }
    else if (RobotRole == EFieldRobotRole::Wisp)
    {
        MovementSoundPath = TEXT("/Game/Audio/Kenney/spaceEngineSmall_000.spaceEngineSmall_000");
        WeaponSoundPath = TEXT("/Game/Audio/Kenney/laserSmall_002.laserSmall_002");
    }
    MovementAudio->SetSound(LoadObject<USoundBase>(nullptr, MovementSoundPath));
    WeaponAudio->SetSound(LoadObject<USoundBase>(nullptr, WeaponSoundPath));

    FLinearColor AccentColor = ChassisColor * 1.55f + FLinearColor(0.02f, 0.05f, 0.07f, 0.0f);
    if (RobotRole == EFieldRobotRole::Bastion) AccentColor = FLinearColor(0.02f, 0.72f, 1.0f);
    else if (RobotRole == EFieldRobotRole::Conduit) AccentColor = FLinearColor(0.02f, 1.0f, 0.68f);
    else if (RobotRole == EFieldRobotRole::Wisp) AccentColor = FLinearColor(0.56f, 0.22f, 1.0f);
    if (TeamId != 0) AccentColor = FLinearColor(1.0f, 0.015f, 0.035f);

    for (UStaticMeshComponent* Mesh : { HeadMesh.Get(), LeftPodMesh.Get(), RightPodMesh.Get(), TailTipMesh.Get() })
    {
        if (Mesh)
        {
            if (UMaterialInstanceDynamic* Material = Mesh->CreateAndSetMaterialInstanceDynamic(0))
            {
                Material->SetVectorParameterValue(TEXT("Color"), AccentColor);
            }
        }
    }
}

void AFieldRobot::SetVisualPart(UStaticMeshComponent* Part, const FVector& Location, const FVector& Scale,
    const FRotator& Rotation, const bool bVisible)
{
    if (!Part) return;
    Part->SetRelativeLocationAndRotation(Location, Rotation);
    Part->SetRelativeScale3D(Scale);
    Part->SetVisibility(bVisible, true);
    Part->SetHiddenInGame(!bVisible, true);
}

void AFieldRobot::ResetVisualConfiguration()
{
    for (UStaticMeshComponent* Mesh : {
        RobotMesh.Get(), HeadMesh.Get(), LeftPodMesh.Get(), RightPodMesh.Get(), LeftUpperArmMesh.Get(),
        RightUpperArmMesh.Get(), LeftForearmMesh.Get(), RightForearmMesh.Get(), LeftUpperLegMesh.Get(),
        RightUpperLegMesh.Get(), LeftLowerLegMesh.Get(), RightLowerLegMesh.Get(), LeftFootMesh.Get(),
        RightFootMesh.Get(), RearHousingMesh.Get(), AuxiliaryLeftLegMesh.Get(), AuxiliaryRightLegMesh.Get(),
        TailBaseMesh.Get(), TailMidMesh.Get(), TailTipMesh.Get() })
    {
        SetVisualPart(Mesh, FVector::ZeroVector, FVector(0.1f), FRotator::ZeroRotator, false);
    }
}

void AFieldRobot::ConfigureBastionVisuals()
{
    // Broad-shouldered upright assault walker: a modern descendant of the original humanoid silhouette.
    SetVisualPart(RobotMesh, FVector(0.0f, 0.0f, 112.0f), FVector(0.72f, 0.84f, 0.62f));
    SetVisualPart(RearHousingMesh, FVector(-28.0f, 0.0f, 103.0f), FVector(0.62f, 0.72f, 0.72f));
    SetVisualPart(HeadMesh, FVector(32.0f, 0.0f, 190.0f), FVector(0.38f, 0.48f, 0.24f));
    SetVisualPart(LeftPodMesh, FVector(2.0f, -94.0f, 137.0f), FVector(0.50f, 0.34f, 0.34f), FRotator(0.0f, 0.0f, -12.0f));
    SetVisualPart(RightPodMesh, FVector(2.0f, 94.0f, 137.0f), FVector(0.50f, 0.34f, 0.34f), FRotator(0.0f, 0.0f, 12.0f));
    SetVisualPart(LeftUpperArmMesh, FVector(0.0f, -104.0f, 86.0f), FVector(0.25f, 0.25f, 0.52f), FRotator(0.0f, 0.0f, -5.0f));
    SetVisualPart(RightUpperArmMesh, FVector(0.0f, 104.0f, 86.0f), FVector(0.25f, 0.25f, 0.52f), FRotator(0.0f, 0.0f, 5.0f));
    SetVisualPart(LeftForearmMesh, FVector(20.0f, -108.0f, 29.0f), FVector(0.30f, 0.30f, 0.48f), FRotator(0.0f, 0.0f, 6.0f));
    SetVisualPart(RightForearmMesh, FVector(20.0f, 108.0f, 29.0f), FVector(0.30f, 0.30f, 0.48f), FRotator(0.0f, 0.0f, -6.0f));
    SetVisualPart(LeftUpperLegMesh, FVector(-10.0f, -42.0f, 34.0f), FVector(0.31f, 0.31f, 0.55f), FRotator(0.0f, 0.0f, -4.0f));
    SetVisualPart(RightUpperLegMesh, FVector(-10.0f, 42.0f, 34.0f), FVector(0.31f, 0.31f, 0.55f), FRotator(0.0f, 0.0f, 4.0f));
    SetVisualPart(LeftLowerLegMesh, FVector(5.0f, -46.0f, -30.0f), FVector(0.27f, 0.27f, 0.54f));
    SetVisualPart(RightLowerLegMesh, FVector(5.0f, 46.0f, -30.0f), FVector(0.27f, 0.27f, 0.54f));
    SetVisualPart(LeftFootMesh, FVector(28.0f, -46.0f, -83.0f), FVector(0.52f, 0.34f, 0.16f));
    SetVisualPart(RightFootMesh, FVector(28.0f, 46.0f, -83.0f), FVector(0.52f, 0.34f, 0.16f));
    CameraBoom->SetRelativeLocation(FVector(42.0f, 0.0f, 190.0f));
    Muzzle->SetRelativeLocation(FVector(64.0f, 0.0f, -4.0f));
}

void AFieldRobot::ConfigureConduitVisuals()
{
    // Low six-legged grid layer with a raised segmented weapon/relay tail.
    SetVisualPart(RobotMesh, FVector(0.0f, 0.0f, 35.0f), FVector(1.50f, 0.92f, 0.34f));
    SetVisualPart(RearHousingMesh, FVector(-78.0f, 0.0f, 44.0f), FVector(0.92f, 0.86f, 0.54f));
    SetVisualPart(HeadMesh, FVector(70.0f, 0.0f, 58.0f), FVector(0.50f, 0.58f, 0.23f));
    SetVisualPart(LeftPodMesh, FVector(116.0f, -48.0f, 35.0f), FVector(0.72f, 0.15f, 0.15f));
    SetVisualPart(RightPodMesh, FVector(116.0f, 48.0f, 35.0f), FVector(0.72f, 0.15f, 0.15f));

    SetVisualPart(LeftUpperArmMesh, FVector(72.0f, -104.0f, 7.0f), FVector(0.17f, 0.17f, 0.72f), FRotator(0.0f, 0.0f, -58.0f));
    SetVisualPart(RightUpperArmMesh, FVector(72.0f, 104.0f, 7.0f), FVector(0.17f, 0.17f, 0.72f), FRotator(0.0f, 0.0f, 58.0f));
    SetVisualPart(LeftForearmMesh, FVector(80.0f, -155.0f, -43.0f), FVector(0.15f, 0.15f, 0.54f), FRotator(0.0f, 0.0f, 35.0f));
    SetVisualPart(RightForearmMesh, FVector(80.0f, 155.0f, -43.0f), FVector(0.15f, 0.15f, 0.54f), FRotator(0.0f, 0.0f, -35.0f));
    SetVisualPart(LeftUpperLegMesh, FVector(-8.0f, -111.0f, 1.0f), FVector(0.18f, 0.18f, 0.76f), FRotator(0.0f, 0.0f, -63.0f));
    SetVisualPart(RightUpperLegMesh, FVector(-8.0f, 111.0f, 1.0f), FVector(0.18f, 0.18f, 0.76f), FRotator(0.0f, 0.0f, 63.0f));
    SetVisualPart(LeftLowerLegMesh, FVector(-5.0f, -165.0f, -44.0f), FVector(0.15f, 0.15f, 0.54f), FRotator(0.0f, 0.0f, 35.0f));
    SetVisualPart(RightLowerLegMesh, FVector(-5.0f, 165.0f, -44.0f), FVector(0.15f, 0.15f, 0.54f), FRotator(0.0f, 0.0f, -35.0f));
    SetVisualPart(AuxiliaryLeftLegMesh, FVector(-92.0f, -108.0f, 0.0f), FVector(0.18f, 0.18f, 0.74f), FRotator(0.0f, 0.0f, -60.0f));
    SetVisualPart(AuxiliaryRightLegMesh, FVector(-92.0f, 108.0f, 0.0f), FVector(0.18f, 0.18f, 0.74f), FRotator(0.0f, 0.0f, 60.0f));
    SetVisualPart(LeftFootMesh, FVector(-102.0f, -160.0f, -46.0f), FVector(0.15f, 0.15f, 0.54f), FRotator(0.0f, 0.0f, 34.0f));
    SetVisualPart(RightFootMesh, FVector(-102.0f, 160.0f, -46.0f), FVector(0.15f, 0.15f, 0.54f), FRotator(0.0f, 0.0f, -34.0f));

    SetVisualPart(TailBaseMesh, FVector(-128.0f, 0.0f, 91.0f), FVector(0.23f, 0.23f, 0.72f), FRotator(0.0f, 28.0f, 0.0f));
    SetVisualPart(TailMidMesh, FVector(-168.0f, 0.0f, 153.0f), FVector(0.20f, 0.20f, 0.62f), FRotator(0.0f, -20.0f, 0.0f));
    SetVisualPart(TailTipMesh, FVector(-151.0f, 0.0f, 213.0f), FVector(0.62f, 0.45f, 0.16f), FRotator(0.0f, 8.0f, 0.0f));
    CameraBoom->SetRelativeLocation(FVector(85.0f, 0.0f, 72.0f));
    Muzzle->SetRelativeLocation(FVector(75.0f, 0.0f, -8.0f));
}

void AFieldRobot::ConfigureWispVisuals()
{
    // Compact birdlike recon walker with the original scout's long reverse-jointed stance.
    SetVisualPart(RobotMesh, FVector(8.0f, 0.0f, 106.0f), FVector(0.52f, 0.56f, 0.42f), FRotator(0.0f, -6.0f, 0.0f));
    SetVisualPart(RearHousingMesh, FVector(-43.0f, 0.0f, 99.0f), FVector(0.70f, 0.78f, 0.66f));
    SetVisualPart(HeadMesh, FVector(49.0f, 0.0f, 134.0f), FVector(0.34f, 0.42f, 0.20f), FRotator(0.0f, -8.0f, 0.0f));
    SetVisualPart(LeftPodMesh, FVector(-17.0f, -61.0f, 103.0f), FVector(0.30f, 0.22f, 0.31f), FRotator(0.0f, 0.0f, -12.0f));
    SetVisualPart(RightPodMesh, FVector(-17.0f, 61.0f, 103.0f), FVector(0.30f, 0.22f, 0.31f), FRotator(0.0f, 0.0f, 12.0f));
    SetVisualPart(LeftUpperLegMesh, FVector(-25.0f, -35.0f, 43.0f), FVector(0.20f, 0.20f, 0.72f), FRotator(-30.0f, 0.0f, -4.0f));
    SetVisualPart(RightUpperLegMesh, FVector(-25.0f, 35.0f, 43.0f), FVector(0.20f, 0.20f, 0.72f), FRotator(-30.0f, 0.0f, 4.0f));
    SetVisualPart(LeftLowerLegMesh, FVector(9.0f, -38.0f, -25.0f), FVector(0.17f, 0.17f, 0.70f), FRotator(26.0f, 0.0f, 0.0f));
    SetVisualPart(RightLowerLegMesh, FVector(9.0f, 38.0f, -25.0f), FVector(0.17f, 0.17f, 0.70f), FRotator(26.0f, 0.0f, 0.0f));
    SetVisualPart(LeftFootMesh, FVector(43.0f, -39.0f, -82.0f), FVector(0.58f, 0.30f, 0.12f), FRotator(-4.0f, 0.0f, 0.0f));
    SetVisualPart(RightFootMesh, FVector(43.0f, 39.0f, -82.0f), FVector(0.58f, 0.30f, 0.12f), FRotator(-4.0f, 0.0f, 0.0f));
    CameraBoom->SetRelativeLocation(FVector(52.0f, 0.0f, 136.0f));
    Muzzle->SetRelativeLocation(FVector(56.0f, 0.0f, -4.0f));
}

void AFieldRobot::UpdateLocomotionVisuals(const float DeltaSeconds)
{
    const FVector CurrentLocation = GetActorLocation();
    const float DistanceMoved = FVector::Dist2D(CurrentLocation, PreviousVisualLocation);
    PreviousVisualLocation = CurrentLocation;

    const bool bBiped = RobotRole == EFieldRobotRole::Bastion || RobotRole == EFieldRobotRole::Wisp;
    const float ActualSpeed = DeltaSeconds > KINDA_SMALL_NUMBER ? DistanceMoved / DeltaSeconds : 0.0f;
    const float SpeedRatio = MaximumMoveSpeed > KINDA_SMALL_NUMBER
        ? FMath::Clamp(ActualSpeed / MaximumMoveSpeed, 0.0f, 1.0f)
        : 0.0f;
    const float TargetBlend = bBiped && SpeedRatio > 0.025f ? FMath::Clamp(SpeedRatio * 1.8f, 0.0f, 1.0f) : 0.0f;
    GaitBlend = FMath::FInterpTo(GaitBlend, TargetBlend, DeltaSeconds, TargetBlend > GaitBlend ? 9.0f : 6.0f);

    if (GaitBlend > 0.01f)
    {
        GaitPhase = FMath::Fmod(GaitPhase + DeltaSeconds * FMath::Lerp(5.5f, 11.5f, SpeedRatio), 2.0f * PI);
    }

    if (MovementAudio)
    {
        const bool bShouldRun = SpeedRatio > 0.025f && OperatingPowerRatio > 0.0f && IsOperational();
        if (bShouldRun)
        {
            MovementAudio->SetPitchMultiplier(0.82f + SpeedRatio * 0.32f);
            MovementAudio->SetVolumeMultiplier((Controller && Controller->IsPlayerController() ? 0.30f : 0.18f)
                * FMath::Lerp(0.55f, 1.0f, SpeedRatio));
            if (!MovementAudio->IsPlaying()) MovementAudio->FadeIn(0.18f);
        }
        else if (MovementAudio->IsPlaying())
        {
            MovementAudio->FadeOut(0.22f, 0.0f);
        }
    }

    if (!bBiped)
    {
        CameraBoom->SetRelativeLocation(RestingCameraLocation);
        return;
    }

    const float Step = FMath::Sin(GaitPhase);
    const float Swing = Step * (RobotRole == EFieldRobotRole::Bastion ? 24.0f : 31.0f) * GaitBlend;
    const float LeftKnee = FMath::Max(0.0f, -Step) * GaitBlend;
    const float RightKnee = FMath::Max(0.0f, Step) * GaitBlend;
    const float StridePulse = FMath::Abs(FMath::Sin(GaitPhase));
    const float BodyBounce = (StridePulse - 0.45f) * (RobotRole == EFieldRobotRole::Bastion ? 4.0f : 3.0f) * GaitBlend;

    if (RobotRole == EFieldRobotRole::Bastion)
    {
        LeftUpperLegMesh->SetRelativeRotation(FRotator(Swing, 0.0f, -4.0f));
        RightUpperLegMesh->SetRelativeRotation(FRotator(-Swing, 0.0f, 4.0f));
        LeftLowerLegMesh->SetRelativeRotation(FRotator(LeftKnee * 22.0f, 0.0f, 0.0f));
        RightLowerLegMesh->SetRelativeRotation(FRotator(RightKnee * 22.0f, 0.0f, 0.0f));
        LeftFootMesh->SetRelativeRotation(FRotator(-Swing * 0.28f, 0.0f, 0.0f));
        RightFootMesh->SetRelativeRotation(FRotator(Swing * 0.28f, 0.0f, 0.0f));

        LeftUpperArmMesh->SetRelativeRotation(FRotator(-Swing * 0.62f, 0.0f, -5.0f));
        RightUpperArmMesh->SetRelativeRotation(FRotator(Swing * 0.62f, 0.0f, 5.0f));
        LeftForearmMesh->SetRelativeRotation(FRotator(LeftKnee * 10.0f, 0.0f, 6.0f));
        RightForearmMesh->SetRelativeRotation(FRotator(RightKnee * 10.0f, 0.0f, -6.0f));

        RobotMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 112.0f + BodyBounce));
        RearHousingMesh->SetRelativeLocation(FVector(-28.0f, 0.0f, 103.0f + BodyBounce));
        HeadMesh->SetRelativeLocation(FVector(32.0f, 0.0f, 190.0f + BodyBounce));
        LeftPodMesh->SetRelativeLocation(FVector(2.0f, -94.0f, 137.0f + BodyBounce));
        RightPodMesh->SetRelativeLocation(FVector(2.0f, 94.0f, 137.0f + BodyBounce));
    }
    else
    {
        LeftUpperLegMesh->SetRelativeRotation(FRotator(-30.0f + Swing, 0.0f, -4.0f));
        RightUpperLegMesh->SetRelativeRotation(FRotator(-30.0f - Swing, 0.0f, 4.0f));
        LeftLowerLegMesh->SetRelativeRotation(FRotator(26.0f + LeftKnee * 28.0f - Swing * 0.28f, 0.0f, 0.0f));
        RightLowerLegMesh->SetRelativeRotation(FRotator(26.0f + RightKnee * 28.0f + Swing * 0.28f, 0.0f, 0.0f));
        LeftFootMesh->SetRelativeRotation(FRotator(-4.0f - Swing * 0.32f, 0.0f, 0.0f));
        RightFootMesh->SetRelativeRotation(FRotator(-4.0f + Swing * 0.32f, 0.0f, 0.0f));

        RobotMesh->SetRelativeLocation(FVector(8.0f, 0.0f, 106.0f + BodyBounce));
        RearHousingMesh->SetRelativeLocation(FVector(-43.0f, 0.0f, 99.0f + BodyBounce));
        HeadMesh->SetRelativeLocation(FVector(49.0f, 0.0f, 134.0f + BodyBounce));
        LeftPodMesh->SetRelativeLocation(FVector(-17.0f, -61.0f, 103.0f + BodyBounce));
        RightPodMesh->SetRelativeLocation(FVector(-17.0f, 61.0f, 103.0f + BodyBounce));
    }

    if (Controller && Controller->IsPlayerController())
    {
        const float BobScale = RobotRole == EFieldRobotRole::Bastion ? 5.0f : 3.5f;
        const float CameraBob = (StridePulse - 0.42f) * BobScale * GaitBlend;
        const float CameraSway = FMath::Cos(GaitPhase) * 1.25f * GaitBlend;
        CameraBoom->SetRelativeLocation(RestingCameraLocation + FVector(0.0f, CameraSway, CameraBob));
    }
    else
    {
        CameraBoom->SetRelativeLocation(RestingCameraLocation);
    }
}

void AFieldRobot::UpdateMissileLock(const float DeltaSeconds)
{
    const bool bCanLock = RobotRole == EFieldRobotRole::Conduit && RobotCamera && IsOperational()
        && Controller && Controller->IsPlayerController() && SensorIntegrity > 0.12f && OperatingPowerRatio > 0.2f;
    if (!bCanLock)
    {
        MissileLockTarget.Reset();
        MissileLockProgress = 0.0f;
        return;
    }

    AActor* Candidate = FindMissileLockCandidate();
    if (!Candidate)
    {
        MissileLockProgress = FMath::FInterpConstantTo(MissileLockProgress, 0.0f, DeltaSeconds, 2.4f);
        if (MissileLockProgress <= KINDA_SMALL_NUMBER) MissileLockTarget.Reset();
        bMissileLockTonePlayed = false;
        return;
    }

    if (MissileLockTarget.Get() != Candidate)
    {
        MissileLockTarget = Candidate;
        MissileLockProgress = 0.0f;
        bMissileLockTonePlayed = false;
        if (USoundBase* AcquireSound = LoadObject<USoundBase>(nullptr,
            TEXT("/Game/Audio/Kenney/forceField_000.forceField_000")))
        {
            UGameplayStatics::PlaySound2D(this, AcquireSound, 0.32f, 1.18f);
        }
    }

    const float LockTime = 1.05f / FMath::Max(0.25f, SensorIntegrity * TargetingIntegrity);
    MissileLockProgress = FMath::Min(1.0f, MissileLockProgress + DeltaSeconds / LockTime);
    if (MissileLockProgress >= 1.0f && !bMissileLockTonePlayed)
    {
        bMissileLockTonePlayed = true;
        if (USoundBase* LockSound = LoadObject<USoundBase>(nullptr,
            TEXT("/Game/Audio/Kenney/forceField_004.forceField_004")))
        {
            UGameplayStatics::PlaySound2D(this, LockSound, 0.48f, 1.34f);
        }
    }
}

AActor* AFieldRobot::FindMissileLockCandidate() const
{
    if (!RobotCamera || !GetWorld()) return nullptr;
    const FVector ViewLocation = RobotCamera->GetComponentLocation();
    const FVector ViewDirection = RobotCamera->GetForwardVector();
    constexpr float MinimumAimDot = 0.9781f; // About a twelve-degree acquisition cone.
    AActor* BestTarget = nullptr;
    float BestScore = -1.0f;

    const auto ConsiderTarget = [&](AActor* Target)
    {
        if (!IsValid(Target)) return;
        if (const AFieldRobot* Robot = Cast<AFieldRobot>(Target))
        {
            if (Robot->GetTeamId() == TeamId || !Robot->IsOperational()) return;
        }

        FVector TargetCenter = Target->GetActorLocation();
        FVector TargetExtent;
        Target->GetActorBounds(false, TargetCenter, TargetExtent);

        const FVector AimPoint = TargetCenter + FVector(0.0f, 0.0f, FMath::Clamp(TargetExtent.Z * 0.18f, 45.0f, 180.0f));
        const FVector ToTarget = AimPoint - ViewLocation;
        const float Distance = ToTarget.Size();
        if (Distance <= KINDA_SMALL_NUMBER || Distance > WeaponRange) return;
        const float AimDot = FVector::DotProduct(ViewDirection, ToTarget / Distance);
        if (AimDot < MinimumAimDot) return;

        const auto IsTargetHit = [Target](const FHitResult& HitResult)
        {
            const AActor* HitActor = HitResult.GetActor();
            const UPrimitiveComponent* HitComponent = HitResult.GetComponent();
            return HitActor == Target
                || (HitActor && (HitActor->GetAttachParentActor() == Target || HitActor->IsOwnedBy(Target)))
                || (HitComponent && HitComponent->GetOwner() == Target);
        };

        const TArray<FVector> LockTracePoints = {
            AimPoint,
            TargetCenter,
            TargetCenter + FVector(0.0f, 0.0f, FMath::Max(90.0f, TargetExtent.Z * 0.65f)),
            TargetCenter - FVector(0.0f, 0.0f, FMath::Max(30.0f, TargetExtent.Z * 0.25f))
        };

        bool bHasClearLockTrace = false;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(MissileLockTrace), true, this);
        Params.AddIgnoredActor(this);
        for (const FVector& TracePoint : LockTracePoints)
        {
            FHitResult Hit;
            const bool bTraceHit = GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, TracePoint,
                ECC_Visibility, Params);
            if (!bTraceHit || IsTargetHit(Hit))
            {
                bHasClearLockTrace = true;
                break;
            }
        }
        if (!bHasClearLockTrace) return;

        const float Score = AimDot - Distance / WeaponRange * 0.012f;
        if (Score > BestScore)
        {
            BestScore = Score;
            BestTarget = Target;
        }
    };

    for (TActorIterator<AEnemyTurret> It(GetWorld()); It; ++It) ConsiderTarget(*It);
    for (TActorIterator<AEnemyCommandCore> It(GetWorld()); It; ++It) ConsiderTarget(*It);
    for (TActorIterator<AFieldRobot> It(GetWorld()); It; ++It) ConsiderTarget(*It);
    for (TActorIterator<APowerRelay> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() != TeamId) ConsiderTarget(*It);
    }
    return BestTarget;
}

bool AFieldRobot::LaunchConduitMissile(AActor* HomingTarget, const FVector& AimPoint,
    const float MissileSpeed, const float DamageScale)
{
    if (!GetWorld() || !Muzzle) return false;
    const FVector MuzzleLocation = Muzzle->GetComponentLocation();
    const FVector LaunchDirection = (AimPoint - MuzzleLocation).GetSafeNormal();
    if (LaunchDirection.IsNearlyZero()) return false;
    const FVector LaunchLocation = MuzzleLocation + LaunchDirection * 135.0f;

    const FTransform SpawnTransform(LaunchDirection.Rotation(), LaunchLocation);
    AFieldMissile* Missile = GetWorld()->SpawnActorDeferred<AFieldMissile>(AFieldMissile::StaticClass(),
        SpawnTransform, this, this, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Missile) return false;
    Missile->ConfigureMissile(WeaponDamage * DamageScale * OperatingPowerRatio * WeaponsIntegrity,
        TeamId, WeaponRange, MissileSpeed, HomingTarget ? HomingTarget->GetRootComponent() : nullptr);
    UGameplayStatics::FinishSpawningActor(Missile, SpawnTransform);
    UE_LOG(LogTemp, Display, TEXT("Conduit missile launched: target=%s range=%.0f"),
        HomingTarget ? *HomingTarget->GetName() : TEXT("none"), WeaponRange);
    ACombatImpactEffect::SpawnEffect(GetWorld(), MuzzleLocation,
        FLinearColor(1.0f, 0.26f, 0.02f), 145.0f);
    return true;
}

void AFieldRobot::TickAutomaticOperation(const float DeltaSeconds)
{
    if (CurrentOrder == EFieldRobotOrder::Manual || OperatingPowerRatio <= 0.0f) return;

    AActor* Enemy = nullptr;
    const float SensorRadius = 65000.0f * FMath::Max(0.2f, SensorIntegrity);
    if (CurrentOrder == EFieldRobotOrder::Sentry || CurrentOrder == EFieldRobotOrder::Patrol
        || CurrentOrder == EFieldRobotOrder::Shadow || CurrentOrder == EFieldRobotOrder::Engage)
    {
        Enemy = FindAutomaticTarget(SensorRadius);
    }
    if (CurrentOrder == EFieldRobotOrder::Engage && Enemy)
    {
        const float Distance = FVector::Dist2D(GetActorLocation(), Enemy->GetActorLocation());
        const float PreferredRange = RobotRole == EFieldRobotRole::Conduit ? 60000.0f
            : (RobotRole == EFieldRobotRole::Bastion ? 28000.0f : 19000.0f);
        if (Distance > PreferredRange || !HasLineOfSightTo(Enemy))
            MoveAutomaticallyToward(Enemy->GetActorLocation(), DeltaSeconds);
        FireAtActor(Enemy);
        return;
    }

    if ((CurrentOrder == EFieldRobotOrder::Sentry || CurrentOrder == EFieldRobotOrder::Patrol
        || CurrentOrder == EFieldRobotOrder::Shadow) && Enemy)
    {
        const float Distance = FVector::Dist2D(GetActorLocation(), Enemy->GetActorLocation());
        const float PreferredRange = RobotRole == EFieldRobotRole::Conduit ? 60000.0f
            : (RobotRole == EFieldRobotRole::Bastion ? 28000.0f : 19000.0f);
        if (Distance > PreferredRange || !HasLineOfSightTo(Enemy))
        {
            MoveAutomaticallyToward(Enemy->GetActorLocation(), DeltaSeconds);
        }
        FireAtActor(Enemy);
        return;
    }

    switch (CurrentOrder)
    {
    case EFieldRobotOrder::GoToPosition:
        MoveAutomaticallyToward(OrderDestination, DeltaSeconds);
        if (FVector::DistSquared2D(GetActorLocation(), OrderDestination) < FMath::Square(1000.0f))
            CurrentOrder = EFieldRobotOrder::HoldPosition;
        break;
    case EFieldRobotOrder::Sentry:
        if (FVector::DistSquared2D(GetActorLocation(), OrderDestination) > FMath::Square(12000.0f))
            MoveAutomaticallyToward(OrderDestination, DeltaSeconds);
        break;
    case EFieldRobotOrder::Patrol:
        PatrolPhase += DeltaSeconds;
        MoveAutomaticallyToward(OrderDestination + FVector(0.0f, FMath::Sin(PatrolPhase * 0.18f) * 18000.0f, 0.0f), DeltaSeconds);
        break;
    case EFieldRobotOrder::Shadow:
        if (OrderTargetUnit.IsValid())
        {
            const FVector ShadowPoint = OrderTargetUnit->GetActorLocation() - OrderTargetUnit->GetActorForwardVector() * 3600.0f;
            if (FVector::DistSquared2D(GetActorLocation(), ShadowPoint) > FMath::Square(2600.0f))
                MoveAutomaticallyToward(ShadowPoint, DeltaSeconds);
        }
        break;
    case EFieldRobotOrder::ReturnToBase:
        for (TActorIterator<APowerGenerator> It(GetWorld()); It; ++It)
        {
            if (It->GetPowerComponent()->GetGridId() == TeamGridId)
            {
                MoveAutomaticallyToward(It->GetActorLocation(), DeltaSeconds);
                if (FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation()) < FMath::Square(430.0f))
                    CurrentOrder = EFieldRobotOrder::HoldPosition;
                break;
            }
        }
        break;
    default:
        break;
    }
}

void AFieldRobot::MoveAutomaticallyToward(const FVector& Destination, const float DeltaSeconds)
{
    FVector Direction = Destination - GetActorLocation();
    Direction.Z = 0.0f;
    if (!Direction.Normalize()) return;

    if (ObstacleAvoidanceTimer > 0.0f)
    {
        const FVector Side = FVector::CrossProduct(FVector::UpVector, Direction) * ObstacleAvoidanceSign;
        Direction = (Direction + Side * 1.35f).GetSafeNormal();
    }
    SetActorRotation(FMath::RInterpTo(GetActorRotation(), Direction.Rotation(), DeltaSeconds,
        4.0f * FMath::Max(0.25f, HelmIntegrity)));
    FHitResult Hit;
    AddActorWorldOffset(GetActorForwardVector() * MaximumMoveSpeed * HelmIntegrity * OperatingPowerRatio * DeltaSeconds,
        true, &Hit);
    if (Hit.bBlockingHit)
    {
        const FVector Right = GetActorRightVector();
        ObstacleAvoidanceSign = FVector::DotProduct(Hit.ImpactNormal, Right) >= 0.0f ? 1.0f : -1.0f;
        if (FMath::Abs(FVector::DotProduct(Hit.ImpactNormal, Right)) < 0.1f)
            ObstacleAvoidanceSign = GetUniqueID() % 2 == 0 ? 1.0f : -1.0f;
        ObstacleAvoidanceTimer = 1.35f;
    }
}

AActor* AFieldRobot::FindAutomaticTarget(const float SearchRadius) const
{
    AActor* BestTarget = nullptr;
    float BestDistanceSquared = FMath::Square(SearchRadius);
    for (TActorIterator<AFieldRobot> It(GetWorld()); It; ++It)
    {
        if (*It == this || It->GetTeamId() == TeamId || !It->IsOperational()) continue;
        const float DistanceSquared = FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation());
        if (DistanceSquared < BestDistanceSquared)
        {
            BestDistanceSquared = DistanceSquared;
            BestTarget = *It;
        }
    }
    const float RelaySearchDistanceSquared = FMath::Square(TeamId == 0 ? SearchRadius : FMath::Min(SearchRadius, 22000.0f));
    for (TActorIterator<APowerRelay> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() == TeamId) continue;
        const float DistanceSquared = FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation());
        if (DistanceSquared < BestDistanceSquared && DistanceSquared < RelaySearchDistanceSquared)
        {
            BestDistanceSquared = DistanceSquared;
            BestTarget = *It;
        }
    }
    if (TeamId == 0)
    {
        for (TActorIterator<AEnemyTurret> It(GetWorld()); It; ++It)
        {
            const float DistanceSquared = FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation());
            if (DistanceSquared < BestDistanceSquared)
            {
                BestDistanceSquared = DistanceSquared;
                BestTarget = *It;
            }
        }
        for (TActorIterator<AEnemyCommandCore> It(GetWorld()); It; ++It)
        {
            const float DistanceSquared = FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation());
            if (DistanceSquared < BestDistanceSquared)
            {
                BestDistanceSquared = DistanceSquared;
                BestTarget = *It;
            }
        }
    }
    return BestTarget;
}

bool AFieldRobot::HasLineOfSightTo(const AActor* Target) const
{
    if (!Target || !GetWorld() || !Muzzle) return false;
    const FVector TargetCenter = Target->GetActorLocation() + FVector(0.0f, 0.0f, 65.0f);
    if (FVector::DistSquared(Muzzle->GetComponentLocation(), TargetCenter) < FMath::Square(350.0f)) return true;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(AutonomousRobotSight), true, this);
    const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, Muzzle->GetComponentLocation(), TargetCenter,
        ECC_Visibility, Params);
    return !bBlocked || Hit.GetActor() == Target;
}

void AFieldRobot::FireAtActor(AActor* Target)
{
    if (!Target || FireCooldown > 0.0f || OperatingPowerRatio < 0.2f || WeaponsIntegrity < 0.12f) return;
    if (RobotRole == EFieldRobotRole::Conduit && HeavyAmmo <= 0) return;

    const FVector Start = Muzzle->GetComponentLocation();
    const FVector AimPoint = Target->GetActorLocation() + FVector(0.0f, 0.0f, 65.0f);
    if (FVector::Distance(Start, AimPoint) > WeaponRange) return;
    const FVector Direction = (AimPoint - Start).GetSafeNormal();
    FHitResult Hit;
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AutomaticRobotWeapon), true, this);
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, AimPoint, ECC_Visibility, QueryParams);
    if (bHit && Hit.GetActor() != Target) return;

    if (TeamId != 0)
    {
        if (!LaunchConduitMissile(Target, AimPoint, 9000.0f, 0.58f)) return;
        if (WeaponAudio) { WeaponAudio->Stop(); WeaponAudio->Play(); }
        FireCooldown = 3.6f / FMath::Max(0.35f, OperatingPowerRatio * WeaponsIntegrity);
        WeaponPowerTimer = 0.75f;
        UE_LOG(LogTemp, Display, TEXT("Enemy AI missile: unit=%s target=%s range=%.0f"),
            *GetName(), *Target->GetName(), FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()));
        return;
    }

    if (RobotRole == EFieldRobotRole::Conduit)
    {
        if (!LaunchConduitMissile(Target, AimPoint)) return;
        if (WeaponAudio) { WeaponAudio->Stop(); WeaponAudio->Play(); }
        FireCooldown = FireInterval / FMath::Max(0.35f, OperatingPowerRatio * WeaponsIntegrity);
        WeaponPowerTimer = 0.75f;
        --HeavyAmmo;
        return;
    }

    FireCooldown = FireInterval / FMath::Max(0.35f, OperatingPowerRatio * WeaponsIntegrity);
    WeaponPowerTimer = 0.35f;
    const FVector ImpactPoint = bHit ? Hit.ImpactPoint : AimPoint;
    DrawDebugLine(GetWorld(), Start, ImpactPoint,
        TeamId == 0 ? FColor(0, 220, 255) : FColor(255, 12, 40), false, 0.1f, 0, 4.0f);
    const FLinearColor ImpactColor = TeamId != 0
        ? FLinearColor(1.0f, 0.02f, 0.1f)
        : (RobotRole == EFieldRobotRole::Bastion
            ? FLinearColor(0.0f, 0.72f, 1.0f) : FLinearColor(0.32f, 0.18f, 1.0f));
    ACombatImpactEffect::SpawnEffect(GetWorld(), ImpactPoint, ImpactColor,
        RobotRole == EFieldRobotRole::Bastion ? 380.0f : 220.0f,
        TeamId != 0 && WeaponDamage >= 50.0f);
    UGameplayStatics::ApplyDamage(Target, WeaponDamage * OperatingPowerRatio * WeaponsIntegrity,
        nullptr, this, UDamageType::StaticClass());
    if (TeamId != 0)
    {
        UE_LOG(LogTemp, Display, TEXT("Enemy AI attack: unit=%s target=%s distance=%.0f"),
            *GetName(), *Target->GetName(), FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()));
    }
}

void AFieldRobot::UpdateBaseRepair(const float DeltaSeconds)
{
    bInRepairBay = false;
    for (TActorIterator<APowerGenerator> It(GetWorld()); It; ++It)
    {
        if (It->GetPowerComponent()->GetGridId() != TeamGridId) continue;
        if (FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation()) <= FMath::Square(520.0f))
        {
            bInRepairBay = true;
            RepairDelay = FMath::Max(0.0f, RepairDelay - DeltaSeconds);
            if (RepairDelay <= 0.0f && It->GetAvailableOutputMW() > 0.0f)
            {
                const AUltrabotsGameMode* GameMode = GetWorld()->GetAuthGameMode<AUltrabotsGameMode>();
                const float RepairAllocation = GameMode ? GameMode->GetRepairPowerAllocation() : 0.25f;
                CurrentHealth = FMath::Min(MaximumHealth, CurrentHealth + 72.0f * RepairAllocation * DeltaSeconds);
                HelmIntegrity = FMath::Min(1.0f, HelmIntegrity + 0.16f * DeltaSeconds);
                SensorIntegrity = FMath::Min(1.0f, SensorIntegrity + 0.16f * DeltaSeconds);
                WeaponsIntegrity = FMath::Min(1.0f, WeaponsIntegrity + 0.16f * DeltaSeconds);
                CommunicationsIntegrity = FMath::Min(1.0f, CommunicationsIntegrity + 0.16f * DeltaSeconds);
                TargetingIntegrity = FMath::Min(1.0f, TargetingIntegrity + 0.16f * DeltaSeconds);

                if (RobotRole == EFieldRobotRole::Conduit && RelayCharges < 6)
                {
                    const float ConstructionAllocation = GameMode ? GameMode->GetConstructionPowerAllocation() : 0.15f;
                    RelayConstructionProgress += ConstructionAllocation * DeltaSeconds;
                    if (RelayConstructionProgress >= 3.0f)
                    {
                        ++RelayCharges;
                        RelayConstructionProgress -= 3.0f;
                    }
                }
            }
            break;
        }
    }

    if (!bInRepairBay && bHasGridCoverage && SecondsSinceDamage > 8.0f)
    {
        CurrentHealth = FMath::Min(MaximumHealth, CurrentHealth + 0.35f * DeltaSeconds);
        HelmIntegrity = FMath::Min(1.0f, HelmIntegrity + 0.003f * DeltaSeconds);
        SensorIntegrity = FMath::Min(1.0f, SensorIntegrity + 0.003f * DeltaSeconds);
        WeaponsIntegrity = FMath::Min(1.0f, WeaponsIntegrity + 0.003f * DeltaSeconds);
        CommunicationsIntegrity = FMath::Min(1.0f, CommunicationsIntegrity + 0.003f * DeltaSeconds);
        TargetingIntegrity = FMath::Min(1.0f, TargetingIntegrity + 0.003f * DeltaSeconds);
    }
}

void AFieldRobot::UpdateStatusLight()
{
    FLinearColor Color = FLinearColor::Red;
    if (TeamId != 0)
    {
        if (OperatingPowerRatio >= 0.5f) Color = FLinearColor(1.0f, 0.0f, 0.12f);
        else if (OperatingPowerRatio > 0.0f) Color = FLinearColor(0.9f, 0.16f, 0.0f);
    }
    else
    {
        if (OperatingPowerRatio >= 0.9f) Color = FLinearColor(0.0f, 0.9f, 1.0f);
        else if (OperatingPowerRatio >= 0.5f) Color = FLinearColor::Yellow;
        else if (OperatingPowerRatio > 0.0f) Color = FLinearColor(1.0f, 0.15f, 0.0f);
    }
    StatusLight->SetLightColor(Color);
    StatusLight->SetIntensity(IsOperational() ? 3200.0f : 300.0f);
}
