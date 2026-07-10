#include "Robots/PowerTestRobot.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Power/PowerComponent.h"
#include "UObject/ConstructorHelpers.h"

APowerTestRobot::APowerTestRobot()
{
    PrimaryActorTick.bCanEverTick = true;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(
        TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(
        TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    if (CubeMesh.Succeeded())
    {
        RobotMesh->SetStaticMesh(CubeMesh.Object);
        RobotMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 55.0f));
        RobotMesh->SetRelativeScale3D(FVector(0.75f, 0.55f, 0.35f));
        RobotMesh->SetCollisionProfileName(TEXT("Pawn"));
    }

    HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
    HeadMesh->SetupAttachment(RootComponent);
    HeadMesh->SetRelativeLocation(FVector(18.0f, 0.0f, 105.0f));
    HeadMesh->SetRelativeScale3D(FVector(0.34f, 0.4f, 0.28f));
    HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (CubeMesh.Succeeded()) HeadMesh->SetStaticMesh(CubeMesh.Object);

    LeftWheelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftWheelMesh"));
    LeftWheelMesh->SetupAttachment(RootComponent);
    LeftWheelMesh->SetRelativeLocation(FVector(0.0f, -60.0f, 35.0f));
    LeftWheelMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
    LeftWheelMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.16f));
    LeftWheelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (CylinderMesh.Succeeded()) LeftWheelMesh->SetStaticMesh(CylinderMesh.Object);

    RightWheelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightWheelMesh"));
    RightWheelMesh->SetupAttachment(RootComponent);
    RightWheelMesh->SetRelativeLocation(FVector(0.0f, 60.0f, 35.0f));
    RightWheelMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
    RightWheelMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.16f));
    RightWheelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (CylinderMesh.Succeeded()) RightWheelMesh->SetStaticMesh(CylinderMesh.Object);

    AntennaMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AntennaMesh"));
    AntennaMesh->SetupAttachment(RootComponent);
    AntennaMesh->SetRelativeLocation(FVector(18.0f, 0.0f, 145.0f));
    AntennaMesh->SetRelativeScale3D(FVector(0.1f));
    AntennaMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (SphereMesh.Succeeded()) AntennaMesh->SetStaticMesh(SphereMesh.Object);

    StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
    StatusLight->SetupAttachment(AntennaMesh);
    StatusLight->SetRelativeLocation(FVector::ZeroVector);
    StatusLight->SetAttenuationRadius(220.0f);
    StatusLight->SetIntensity(1800.0f);
    StatusLight->SetCastShadows(false);

    Power->SetPowerRole(EPowerRole::Consumer);
    Power->SetRequestedPowerMW(ActivePowerDemandMW);
}

void APowerTestRobot::BeginPlay()
{
    Super::BeginPlay();
    ResetPatrolOrigin();
    AssignTask(ERobotTaskType::Patrol, nullptr);
    UpdatePowerVisuals(Power->GetPowerState(), Power->GetSupplyRatio());
}

void APowerTestRobot::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    Power->SetRequestedPowerMW(bTestEnabled ? ActivePowerDemandMW : 0.0f);

    const EPowerState PowerState = Power->GetPowerState();
    const float SupplyRatio = bTestEnabled ? Power->GetSupplyRatio() : 0.0f;
    const bool bGridAllowsMovement = PowerState != EPowerState::Offline
        && PowerState != EPowerState::Overloaded
        && SupplyRatio > KINDA_SMALL_NUMBER;

    EffectiveSpeed = bGridAllowsMovement ? MaximumMoveSpeed * SupplyRatio : 0.0f;
    if (bAutoPatrol && EffectiveSpeed > 0.0f && PatrolDistance > KINDA_SMALL_NUMBER)
    {
        const float DistanceAlongRoute = FVector::DotProduct(GetActorLocation() - PatrolOrigin, PatrolAxis);
        if (DistanceAlongRoute >= PatrolDistance) PatrolDirection = -1.0f;
        else if (DistanceAlongRoute <= 0.0f) PatrolDirection = 1.0f;

        FHitResult Hit;
        const FVector Delta = PatrolAxis * PatrolDirection * EffectiveSpeed * DeltaSeconds;
        AddActorWorldOffset(Delta, true, &Hit);
        if (Hit.bBlockingHit) PatrolDirection *= -1.0f;

        const float WheelDegrees = (EffectiveSpeed * DeltaSeconds) * 2.0f * PatrolDirection;
        LeftWheelMesh->AddLocalRotation(FRotator(0.0f, WheelDegrees, 0.0f));
        RightWheelMesh->AddLocalRotation(FRotator(0.0f, WheelDegrees, 0.0f));
    }

    if (PowerState != LastVisualState || !FMath::IsNearlyEqual(SupplyRatio, LastVisualSupplyRatio, 0.02f))
    {
        UpdatePowerVisuals(PowerState, SupplyRatio);
    }

    TelemetryTimer += DeltaSeconds;
    if (TelemetryTimer >= 0.25f)
    {
        TelemetryTimer = 0.0f;
        OnPowerTelemetry.Broadcast(PowerState, SupplyRatio, EffectiveSpeed);
    }
}

void APowerTestRobot::SetTestEnabled(const bool bEnabled)
{
    bTestEnabled = bEnabled;
    if (!bTestEnabled) EffectiveSpeed = 0.0f;
}

void APowerTestRobot::ResetPatrolOrigin()
{
    PatrolOrigin = GetActorLocation();
    PatrolAxis = GetActorForwardVector().GetSafeNormal();
    PatrolDirection = 1.0f;
}

void APowerTestRobot::UpdatePowerVisuals(const EPowerState NewPowerState, const float SupplyRatio)
{
    LastVisualState = NewPowerState;
    LastVisualSupplyRatio = SupplyRatio;

    FLinearColor StatusColor = FLinearColor::Red;
    float Intensity = 700.0f;
    switch (NewPowerState)
    {
    case EPowerState::Stable:
        StatusColor = FLinearColor::Green;
        Intensity = 2200.0f;
        break;
    case EPowerState::Brownout:
        StatusColor = FLinearColor::Yellow;
        Intensity = 1700.0f;
        break;
    case EPowerState::Underpowered:
        StatusColor = FLinearColor(1.0f, 0.2f, 0.0f);
        Intensity = 1200.0f;
        break;
    case EPowerState::Overloaded:
        StatusColor = FLinearColor(1.0f, 0.0f, 0.2f);
        Intensity = 2600.0f;
        break;
    case EPowerState::Offline:
    default:
        break;
    }

    StatusLight->SetLightColor(StatusColor);
    StatusLight->SetIntensity(Intensity);
}
