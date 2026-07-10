#include "Combat/FieldMine.h"

#include "Combat/CombatImpactEffect.h"
#include "Combat/EnemyCommandCore.h"
#include "Combat/EnemyTurret.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Robots/FieldRobot.h"
#include "UObject/ConstructorHelpers.h"

AFieldMine::AFieldMine()
{
    PrimaryActorTick.bCanEverTick = true;

    Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
    Trigger->InitSphereRadius(TriggerRadius);
    Trigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SetRootComponent(Trigger);

    MineMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MineMesh"));
    MineMesh->SetupAttachment(Trigger);
    MineMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 12.0f));
    MineMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 0.10f));
    MineMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylinderMesh.Succeeded()) MineMesh->SetStaticMesh(CylinderMesh.Object);

    ArmedLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ArmedLight"));
    ArmedLight->SetupAttachment(MineMesh);
    ArmedLight->SetRelativeLocation(FVector(0.0f, 0.0f, 35.0f));
    ArmedLight->SetLightColor(FLinearColor(0.05f, 1.0f, 0.28f));
    ArmedLight->SetIntensity(0.0f);
    ArmedLight->SetAttenuationRadius(120.0f);
    ArmedLight->SetCastShadows(false);
}

void AFieldMine::BeginPlay()
{
    Super::BeginPlay();
    if (UMaterialInstanceDynamic* Material = MineMesh->CreateAndSetMaterialInstanceDynamic(0))
    {
        Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.015f, 0.06f, 0.045f));
    }
}

void AFieldMine::ConfigureMine(const int32 NewTeamId)
{
    TeamId = NewTeamId;
}

void AFieldMine::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    TimeAlive += DeltaSeconds;
    if (bDetonated || TimeAlive < ArmingDelay) return;

    ArmedLight->SetIntensity(120.0f);
    AActor* ClosestTarget = nullptr;
    float ClosestDistanceSquared = FMath::Square(TriggerRadius);

    if (TeamId == 0)
    {
        for (TActorIterator<AEnemyTurret> It(GetWorld()); It; ++It)
        {
            const float DistanceSquared = FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation());
            if (DistanceSquared < ClosestDistanceSquared)
            {
                ClosestDistanceSquared = DistanceSquared;
                ClosestTarget = *It;
            }
        }
        for (TActorIterator<AEnemyCommandCore> It(GetWorld()); It; ++It)
        {
            const float DistanceSquared = FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation());
            if (DistanceSquared < ClosestDistanceSquared)
            {
                ClosestDistanceSquared = DistanceSquared;
                ClosestTarget = *It;
            }
        }
    }
    for (TActorIterator<AFieldRobot> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() == TeamId || !It->IsOperational()) continue;
        const float DistanceSquared = FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation());
        if (DistanceSquared < ClosestDistanceSquared)
        {
            ClosestDistanceSquared = DistanceSquared;
            ClosestTarget = *It;
        }
    }

    if (ClosestTarget) Detonate(ClosestTarget);
}

void AFieldMine::Detonate(AActor* TriggeringActor)
{
    bDetonated = true;
    UGameplayStatics::ApplyRadialDamage(GetWorld(), Damage, GetActorLocation(), TriggerRadius * 1.3f,
        UDamageType::StaticClass(), TArray<AActor*>(), this, nullptr, true);
    ACombatImpactEffect::SpawnEffect(GetWorld(), GetActorLocation() + FVector(0.0f, 0.0f, 28.0f),
        FLinearColor(0.0f, 0.72f, 1.0f), TriggerRadius * 1.6f, true);
    ArmedLight->SetLightColor(FLinearColor(0.0f, 0.85f, 1.0f));
    ArmedLight->SetIntensity(9000.0f);
    MineMesh->SetVisibility(false);
    SetLifeSpan(0.18f);
}
