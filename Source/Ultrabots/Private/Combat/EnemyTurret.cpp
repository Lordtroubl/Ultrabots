#include "Combat/EnemyTurret.h"

#include "Combat/CombatImpactEffect.h"
#include "Combat/FieldMissile.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Power/PowerRelay.h"
#include "Robots/FieldRobot.h"
#include "UObject/ConstructorHelpers.h"

AEnemyTurret::AEnemyTurret()
{
    PrimaryActorTick.bCanEverTick = true;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

    BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
    SetRootComponent(BaseMesh);
    BaseMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 1.1f));
    BaseMesh->SetCollisionProfileName(TEXT("BlockAll"));
    if (CylinderMesh.Succeeded()) BaseMesh->SetStaticMesh(CylinderMesh.Object);

    TurretHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TurretHead"));
    TurretHead->SetupAttachment(BaseMesh);
    TurretHead->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f));
    TurretHead->SetRelativeScale3D(FVector(0.85f, 0.35f, 0.3f));
    TurretHead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (CubeMesh.Succeeded()) TurretHead->SetStaticMesh(CubeMesh.Object);

    WeaponLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WeaponLight"));
    WeaponLight->SetupAttachment(TurretHead);
    WeaponLight->SetRelativeLocation(FVector(55.0f, 0.0f, 0.0f));
    WeaponLight->SetLightColor(FLinearColor(1.0f, 0.0f, 0.15f));
    WeaponLight->SetIntensity(4200.0f);
    WeaponLight->SetAttenuationRadius(450.0f);
    WeaponLight->SetCastShadows(false);
}

void AEnemyTurret::BeginPlay()
{
    Super::BeginPlay();
    CurrentHealth = MaximumHealth;
    UMaterialInterface* EnemyMaterial = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Art/Materials/M_PC_BronzeBrown.M_PC_BronzeBrown"));
    for (UStaticMeshComponent* Mesh : { BaseMesh.Get(), TurretHead.Get() })
    {
        if (EnemyMaterial)
        {
            Mesh->SetMaterial(0, EnemyMaterial);
        }
    }
}

void AEnemyTurret::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    FireCooldown = FMath::Max(0.0f, FireCooldown - DeltaSeconds);
    if (FireCooldown > 0.0f || CurrentHealth <= 0.0f) return;

    AActor* Target = nullptr;
    float BestDistanceSquared = FMath::Square(AttackRange);
    for (TActorIterator<AFieldRobot> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() != 0 || !It->IsOperational()) continue;
        const float DistanceSquared = FVector::DistSquared(GetActorLocation(), It->GetActorLocation());
        if (DistanceSquared < BestDistanceSquared)
        {
            BestDistanceSquared = DistanceSquared;
            Target = *It;
        }
    }
    for (TActorIterator<APowerRelay> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() != 0) continue;
        const float DistanceSquared = FVector::DistSquared(GetActorLocation(), It->GetActorLocation());
        if (DistanceSquared < BestDistanceSquared)
        {
            BestDistanceSquared = DistanceSquared;
            Target = *It;
        }
    }
    if (!Target) return;

    const FVector Start = WeaponLight->GetComponentLocation();
    const FVector AimPoint = Target->GetActorLocation() + FVector(0.0f, 0.0f,
        Cast<APowerRelay>(Target) ? 130.0f : 70.0f);
    const FVector Direction = (AimPoint - Start).GetSafeNormal();
    TurretHead->SetWorldRotation(Direction.Rotation());

    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyTurret), true, this);
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, AimPoint, ECC_Visibility, Params);
    if (bHit && Hit.GetActor() == Target)
    {
        const FVector LaunchLocation = Start + Direction * 85.0f;
        const FTransform MissileTransform(Direction.Rotation(), LaunchLocation);
        AFieldMissile* Missile = GetWorld()->SpawnActorDeferred<AFieldMissile>(AFieldMissile::StaticClass(),
            MissileTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if (Missile)
        {
            Missile->ConfigureMissile(AttackDamage, 1, AttackRange, 9000.0f, Target->GetRootComponent());
            UGameplayStatics::FinishSpawningActor(Missile, MissileTransform);
            ACombatImpactEffect::SpawnEffect(GetWorld(), Start,
                FLinearColor(1.0f, 0.02f, 0.08f), 130.0f);
        }
    }
    FireCooldown = FireInterval;
}

float AEnemyTurret::TakeDamage(const float DamageAmount, const FDamageEvent& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    const float Applied = FMath::Max(0.0f, DamageAmount);
    CurrentHealth = FMath::Max(0.0f, CurrentHealth - Applied);
    if (CurrentHealth <= 0.0f) Destroy();
    return Applied;
}
