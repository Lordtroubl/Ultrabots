#include "Core/UltrabotsGameMode.h"

#include "Combat/EnemyCommandCore.h"
#include "Combat/EnemyTurret.h"
#include "Components/AudioComponent.h"
#include "DrawDebugHelpers.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "HighResScreenshot.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/WorldSettings.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/UltrabotsPlayerController.h"
#include "Power/PowerComponent.h"
#include "Power/PowerGenerator.h"
#include "Power/PowerRelay.h"
#include "Robots/FieldRobot.h"
#include "Sound/AmbientSound.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UI/PrototypeHUD.h"

AUltrabotsGameMode::AUltrabotsGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PlayerControllerClass = AUltrabotsPlayerController::StaticClass();
    HUDClass = APrototypeHUD::StaticClass();
    DefaultPawnClass = nullptr;
}

void AUltrabotsGameMode::BeginPlay()
{
    Super::BeginPlay();
    BuildPrototypeArena();
}

void AUltrabotsGameMode::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    int32 ActiveRelayCount = 0;
    for (TActorIterator<APowerRelay> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() == 0 && It->IsRelayPowered()) ++ActiveRelayCount;
    }
    const float RelayUpkeepMW = ActiveRelayCount * 0.32f;
    const float EffectiveNetOutputMW = FMath::Max(0.0f, 14.0f * NetPowerAllocation - RelayUpkeepMW);
    for (TActorIterator<APowerGenerator> It(GetWorld()); It; ++It)
    {
        if (It->GetPowerComponent()->GetGridId() == TEXT("PlayerGrid"))
            It->SetOutputPercent(EffectiveNetOutputMW / 14.0f);
    }
    if (MissionState == EPrototypeMissionState::Active)
    {
        if (!EnemyCore.IsValid())
        {
            MissionState = EPrototypeMissionState::Victory;
        }
        else
        {
            bool bAnyFriendlyOperational = false;
            for (TActorIterator<AFieldRobot> It(GetWorld()); It; ++It)
            {
                if (It->GetTeamId() == 0 && It->IsOperational())
                {
                    bAnyFriendlyOperational = true;
                    break;
                }
            }
            if (!bAnyFriendlyOperational) MissionState = EPrototypeMissionState::Defeat;
        }
    }

    VisualizationTimer += DeltaSeconds;
    if (VisualizationTimer >= 0.1f)
    {
        VisualizationTimer = 0.0f;
        DrawPowerVisualization();
    }
}

void AUltrabotsGameMode::SetBasePowerPriority(const EBasePowerPriority NewPriority)
{
    BasePowerPriority = NewPriority;
    switch (BasePowerPriority)
    {
    case EBasePowerPriority::Net:
        NetPowerAllocation = 0.82f; RepairPowerAllocation = 0.12f; ConstructionPowerAllocation = 0.06f;
        break;
    case EBasePowerPriority::Repair:
        NetPowerAllocation = 0.48f; RepairPowerAllocation = 0.45f; ConstructionPowerAllocation = 0.07f;
        break;
    case EBasePowerPriority::Construction:
        NetPowerAllocation = 0.50f; RepairPowerAllocation = 0.15f; ConstructionPowerAllocation = 0.35f;
        break;
    case EBasePowerPriority::Balanced:
    default:
        NetPowerAllocation = 0.60f; RepairPowerAllocation = 0.25f; ConstructionPowerAllocation = 0.15f;
        break;
    }
}

FText AUltrabotsGameMode::GetObjectiveText() const
{
    switch (MissionState)
    {
    case EPrototypeMissionState::Victory:
        return NSLOCTEXT("Ultrabots", "PrototypeVictory", "MISSION COMPLETE // CORE NEUTRALIZED");
    case EPrototypeMissionState::Defeat:
        return NSLOCTEXT("Ultrabots", "PrototypeDefeat", "LINK COLLAPSED // SQUAD DISABLED");
    case EPrototypeMissionState::Active:
    default:
        return NSLOCTEXT("Ultrabots", "PrototypeObjective", "STEAL NODES // DESTROY ENEMY CORE");
    }
}

void AUltrabotsGameMode::BuildPrototypeArena()
{
    UWorld* World = GetWorld();
    if (!World) return;

    // The arena is assembled entirely at runtime, so every light is dynamic and
    // the host map must never wait for a baked Lightmass pass.
    World->GetWorldSettings()->bForceNoPrecomputedLighting = true;

    World->SpawnActor<ASkyAtmosphere>(ASkyAtmosphere::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

    ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(),
        FVector::ZeroVector, FRotator(-32.0f, -38.0f, 0.0f));
    if (Sun)
    {
        UDirectionalLightComponent* SunComponent = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
        SunComponent->SetMobility(EComponentMobility::Movable);
        SunComponent->SetIntensity(4.0f);
        SunComponent->SetLightColor(FLinearColor(0.52f, 0.66f, 1.0f), false);
        SunComponent->SetAtmosphereSunLight(true);
    }

    ASkyLight* SkyLight = World->SpawnActor<ASkyLight>();
    if (SkyLight)
    {
        SkyLight->GetLightComponent()->SetMobility(EComponentMobility::Movable);
        SkyLight->GetLightComponent()->SetIntensity(0.32f);
        SkyLight->GetLightComponent()->SetLightColor(FLinearColor(0.18f, 0.28f, 0.48f));
        SkyLight->GetLightComponent()->SetRealTimeCapture(true);
    }

    AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>();
    if (Fog)
    {
        Fog->GetComponent()->SetFogDensity(0.00055f);
        Fog->GetComponent()->SetFogHeightFalloff(0.08f);
        Fog->GetComponent()->SetFogInscatteringColor(FLinearColor(0.018f, 0.055f, 0.11f));
        Fog->GetComponent()->SetVolumetricFog(true);
        Fog->GetComponent()->SetVolumetricFogAlbedo(FColor(80, 135, 180));
        Fog->GetComponent()->SetVolumetricFogDistance(300000.0f);
    }

    UMaterialInterface* FloorMaterial = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Art/Materials/M_MetallicFloor.M_MetallicFloor"));
    UMaterialInterface* ConcreteMaterial = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Art/Materials/M_PC_ConcreteGray.M_PC_ConcreteGray"));
    UMaterialInterface* GoldMaterial = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Art/Materials/M_PC_ChampagneGold.M_PC_ChampagneGold"));

    constexpr float HalfMapExtent = 160934.0f;
    constexpr float FullMapMeshScale = HalfMapExtent * 2.0f / 100.0f;
    SpawnBlock(FVector(0.0f, 0.0f, -60.0f), FVector(FullMapMeshScale, FullMapMeshScale, 1.0f),
        FLinearColor(0.008f, 0.018f, 0.028f), FloorMaterial);
    SpawnBlock(FVector(0.0f, -HalfMapExtent, 390.0f), FVector(FullMapMeshScale, 1.0f, 8.0f),
        FLinearColor(0.025f, 0.055f, 0.08f), ConcreteMaterial);
    SpawnBlock(FVector(0.0f, HalfMapExtent, 390.0f), FVector(FullMapMeshScale, 1.0f, 8.0f),
        FLinearColor(0.025f, 0.055f, 0.08f), ConcreteMaterial);
    SpawnBlock(FVector(-HalfMapExtent, 0.0f, 390.0f), FVector(1.0f, FullMapMeshScale, 8.0f),
        FLinearColor(0.025f, 0.055f, 0.08f), ConcreteMaterial);
    SpawnBlock(FVector(HalfMapExtent, 0.0f, 390.0f), FVector(1.0f, FullMapMeshScale, 8.0f),
        FLinearColor(0.08f, 0.015f, 0.03f));

    SpawnBlock(FVector(-145000.0f, 0.0f, -9.0f), FVector(12.0f, 10.0f, 0.05f),
        FLinearColor(0.03f, 0.08f, 0.1f), ConcreteMaterial);
    for (const FVector& PylonLocation : { FVector(-149000.0f, -1200.0f, 190.0f), FVector(-149000.0f, 1200.0f, 190.0f) })
    {
        SpawnBlock(PylonLocation, FVector(0.9f, 0.9f, 4.0f), FLinearColor(0.35f, 0.28f, 0.08f), GoldMaterial);
    }

    FRandomStream TerrainRandom(1993);
    int32 SpawnedTerrainBlocks = 0;
    while (SpawnedTerrainBlocks < 96)
    {
        const FVector2D Candidate(TerrainRandom.FRandRange(-145000.0f, 145000.0f),
            TerrainRandom.FRandRange(-145000.0f, 145000.0f));
        if (FVector2D::Distance(Candidate, FVector2D(-145000.0f, 0.0f)) < 14000.0f
            || FVector2D::Distance(Candidate, FVector2D(140000.0f, 0.0f)) < 14000.0f)
        {
            continue;
        }
        const FVector Scale(TerrainRandom.FRandRange(8.0f, 40.0f), TerrainRandom.FRandRange(8.0f, 40.0f),
            TerrainRandom.FRandRange(3.0f, 18.0f));
        const FVector Location(Candidate.X, Candidate.Y, Scale.Z * 50.0f - 10.0f);
        SpawnBlock(Location, Scale, FLinearColor(0.025f, 0.055f, 0.075f), ConcreteMaterial);
        ++SpawnedTerrainBlocks;
    }

    APostProcessVolume* PostProcess = World->SpawnActor<APostProcessVolume>();
    if (PostProcess)
    {
        PostProcess->bUnbound = true;
        PostProcess->Settings.bOverride_BloomIntensity = true;
        PostProcess->Settings.BloomIntensity = 0.9f;
        PostProcess->Settings.bOverride_VignetteIntensity = true;
        PostProcess->Settings.VignetteIntensity = 0.34f;
        PostProcess->Settings.bOverride_AutoExposureMethod = true;
        PostProcess->Settings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
        PostProcess->Settings.bOverride_AutoExposureBias = true;
        PostProcess->Settings.AutoExposureBias = -1.15f;
        PostProcess->Settings.bOverride_ColorSaturation = true;
        PostProcess->Settings.ColorSaturation = FVector4(0.9f, 0.95f, 1.08f, 1.0f);
    }

    APowerGenerator* Generator = World->SpawnActor<APowerGenerator>(APowerGenerator::StaticClass(), FVector(-145000.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
    if (Generator)
    {
        Generator->GetPowerComponent()->SetGridId(TEXT("PlayerGrid"));
        Generator->SetMaximumOutputMW(14.0f);
    }

    if (USoundBase* BaseHumSound = LoadObject<USoundBase>(nullptr,
        TEXT("/Game/Audio/Kenney/computerNoise_000.computerNoise_000")))
    {
        AAmbientSound* BaseHum = World->SpawnActor<AAmbientSound>(AAmbientSound::StaticClass(),
            FVector(-145000.0f, 0.0f, 180.0f), FRotator::ZeroRotator);
        if (BaseHum)
        {
            UAudioComponent* Audio = BaseHum->GetAudioComponent();
            Audio->SetSound(BaseHumSound);
            Audio->SetVolumeMultiplier(0.16f);
            Audio->bAllowSpatialization = true;
            Audio->bOverrideAttenuation = true;
            Audio->AttenuationOverrides.bAttenuate = true;
            Audio->AttenuationOverrides.AttenuationShapeExtents = FVector(1100.0f, 0.0f, 0.0f);
            Audio->AttenuationOverrides.FalloffDistance = 6500.0f;
            Audio->Play();
        }
    }

    for (const float X : { -105000.0f, -65000.0f })
    {
        APowerRelay* Relay = World->SpawnActor<APowerRelay>(APowerRelay::StaticClass(), FVector(X, 0.0f, 0.0f), FRotator::ZeroRotator);
        if (Relay) Relay->ConfigureRelay(TEXT("PlayerGrid"), 0);
    }

    APowerGenerator* EnemyGenerator = World->SpawnActor<APowerGenerator>(APowerGenerator::StaticClass(),
        FVector(145000.0f, -5500.0f, 0.0f), FRotator::ZeroRotator);
    if (EnemyGenerator)
    {
        EnemyGenerator->GetPowerComponent()->SetGridId(TEXT("EnemyGrid"));
        EnemyGenerator->SetMaximumOutputMW(12.0f);
    }
    const TArray<FVector> EnemyNodeLocations = {
        FVector(-15000.0f, 12000.0f, 0.0f), FVector(28000.0f, 18000.0f, 0.0f),
        FVector(70000.0f, -5000.0f, 0.0f), FVector(110000.0f, 5000.0f, 0.0f)
    };
    for (const FVector& Location : EnemyNodeLocations)
    {
        APowerRelay* EnemyNode = World->SpawnActor<APowerRelay>(APowerRelay::StaticClass(), Location, FRotator::ZeroRotator);
        if (EnemyNode) EnemyNode->ConfigureRelay(TEXT("EnemyGrid"), 1);
    }

    const struct FRobotSpawn { EFieldRobotRole Role; FVector Location; } RobotSpawns[] = {
        { EFieldRobotRole::Bastion, FVector(-139000.0f, -900.0f, 90.0f) },
        { EFieldRobotRole::Conduit, FVector(-138000.0f, 0.0f, 90.0f) },
        { EFieldRobotRole::Wisp, FVector(-139000.0f, 900.0f, 90.0f) }
    };
    for (const FRobotSpawn& Spawn : RobotSpawns)
    {
        const FTransform Transform(FRotator::ZeroRotator, Spawn.Location);
        AFieldRobot* Robot = World->SpawnActorDeferred<AFieldRobot>(AFieldRobot::StaticClass(), Transform, nullptr, nullptr,
            ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
        if (Robot)
        {
            Robot->ConfigureRobot(Spawn.Role, TEXT("PlayerGrid"), 0);
            UGameplayStatics::FinishSpawningActor(Robot, Transform);
        }
    }

    const FTransform EnemyHunterTransform(FRotator(0.0f, 180.0f, 0.0f),
        FVector(-45000.0f, 25000.0f, 90.0f));
    AFieldRobot* EnemyHunter = World->SpawnActorDeferred<AFieldRobot>(AFieldRobot::StaticClass(),
        EnemyHunterTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
    if (EnemyHunter)
    {
        EnemyHunter->ConfigureRobot(EFieldRobotRole::Bastion, TEXT("EnemyGrid"), 1);
        EnemyHunter->SetAutonomousOrder(EFieldRobotOrder::Patrol, FVector(-30000.0f, 12000.0f, 0.0f));
        UGameplayStatics::FinishSpawningActor(EnemyHunter, EnemyHunterTransform);
    }

    EnemyCore = World->SpawnActor<AEnemyCommandCore>(AEnemyCommandCore::StaticClass(), FVector(140000.0f, 0.0f, 190.0f), FRotator::ZeroRotator);
    const TArray<FVector> TurretLocations = {
        FVector(-10000.0f, -32000.0f, 55.0f), FVector(25000.0f, 38000.0f, 55.0f),
        FVector(60000.0f, -26000.0f, 55.0f), FVector(90000.0f, 34000.0f, 55.0f),
        FVector(120000.0f, -12000.0f, 55.0f), FVector(132000.0f, 17000.0f, 55.0f)
    };
    for (const FVector& Location : TurretLocations)
    {
        World->SpawnActor<AEnemyTurret>(AEnemyTurret::StaticClass(), Location, FRotator(0.0f, 180.0f, 0.0f));
    }

    // Optional capture-only camera used for clean promotional images; normal gameplay never enters this path.
    if (FParse::Param(FCommandLine::Get(), TEXT("BotShowcase")))
    {
        const FVector CameraLocation(-136000.0f, 0.0f, 220.0f);
        const FRotator CameraRotation(-1.0f, 180.0f, 0.0f);
        if (ACameraActor* ShowcaseCamera = World->SpawnActor<ACameraActor>(CameraLocation, CameraRotation))
        {
            ShowcaseCamera->GetCameraComponent()->SetFieldOfView(62.0f);
            FTimerHandle CaptureTimer;
            World->GetTimerManager().SetTimer(CaptureTimer, [World, ShowcaseCamera]()
            {
                if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(World, 0))
                    PlayerController->SetViewTarget(ShowcaseCamera);
                GetHighResScreenshotConfig().ResolutionMultiplier = 3.0f;
                if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
                    GEngine->GameViewport->Viewport->TakeHighResScreenShot();
            }, 2.0f, false);
        }
    }
}

AStaticMeshActor* AUltrabotsGameMode::SpawnBlock(const FVector& Location, const FVector& Scale, const FLinearColor& Color,
    UMaterialInterface* SurfaceMaterial)
{
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube) return nullptr;
    AStaticMeshActor* Block = GetWorld()->SpawnActor<AStaticMeshActor>(Location, FRotator::ZeroRotator);
    if (!Block) return nullptr;
    UStaticMeshComponent* Mesh = Block->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(Cube);
    Mesh->SetWorldScale3D(Scale);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    if (SurfaceMaterial)
    {
        Mesh->SetMaterial(0, SurfaceMaterial);
    }
    else if (UMaterialInstanceDynamic* Material = Mesh->CreateAndSetMaterialInstanceDynamic(0))
    {
        Material->SetVectorParameterValue(TEXT("Color"), Color);
    }
    return Block;
}

void AUltrabotsGameMode::DrawPowerVisualization()
{
    UWorld* World = GetWorld();
    if (!World) return;
    for (TActorIterator<APowerGenerator> It(World); It; ++It)
    {
        DrawDebugCircle(World, It->GetActorLocation() + FVector(0.0f, 0.0f, 8.0f), It->GetCoverageRadius(), 64,
            FColor(0, 130, 180), false, 0.13f, 0, 3.0f, FVector(1, 0, 0), FVector(0, 1, 0), false);
    }
    for (TActorIterator<APowerRelay> It(World); It; ++It)
    {
        const FColor Color = It->GetTeamId() == 0
            ? (It->IsRelayPowered() ? FColor(0, 210, 255) : FColor(245, 125, 10))
            : (It->IsRelayPowered() ? FColor(255, 10, 35) : FColor(110, 0, 8));
        DrawDebugCircle(World, It->GetActorLocation() + FVector(0.0f, 0.0f, 8.0f), It->GetCoverageRadius(), 48,
            Color, false, 0.13f, 0, 2.0f, FVector(1, 0, 0), FVector(0, 1, 0), false);
    }
}
