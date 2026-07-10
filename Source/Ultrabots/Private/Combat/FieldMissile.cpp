#include "Combat/FieldMissile.h"

#include "Combat/CombatImpactEffect.h"
#include "Combat/EnemyCommandCore.h"
#include "Combat/EnemyTurret.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Power/PowerRelay.h"
#include "Robots/FieldRobot.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/ConstructorHelpers.h"

AFieldMissile::AFieldMissile()
{
    PrimaryActorTick.bCanEverTick = true;

    Collision = CreateDefaultSubobject<USphereComponent>(TEXT("MissileCollision"));
    Collision->InitSphereRadius(22.0f);
    Collision->SetCollisionObjectType(ECC_WorldDynamic);
    Collision->SetCollisionResponseToAllChannels(ECR_Block);
    Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    Collision->SetGenerateOverlapEvents(false);
    Collision->SetUseCCD(true);
    Collision->SetNotifyRigidBodyCollision(true);
    Collision->OnComponentHit.AddDynamic(this, &AFieldMissile::HandleImpact);
    SetRootComponent(Collision);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MissileBody"));
    BodyMesh->SetupAttachment(Collision);
    BodyMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
    BodyMesh->SetRelativeScale3D(FVector(0.20f, 0.20f, 1.05f));
    BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (CylinderMesh.Succeeded()) BodyMesh->SetStaticMesh(CylinderMesh.Object);

    NoseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MissileNose"));
    NoseMesh->SetupAttachment(Collision);
    NoseMesh->SetRelativeLocation(FVector(70.0f, 0.0f, 0.0f));
    NoseMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
    NoseMesh->SetRelativeScale3D(FVector(0.22f, 0.22f, 0.40f));
    NoseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (ConeMesh.Succeeded()) NoseMesh->SetStaticMesh(ConeMesh.Object);

    for (int32 FinIndex = 0; FinIndex < 4; ++FinIndex)
    {
        UStaticMeshComponent* Fin = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("MissileFin_%d"), FinIndex));
        Fin->SetupAttachment(Collision);
        const bool bVertical = FinIndex >= 2;
        const float Side = (FinIndex % 2 == 0) ? -1.0f : 1.0f;
        Fin->SetRelativeLocation(FVector(-36.0f, bVertical ? 0.0f : Side * 24.0f, bVertical ? Side * 24.0f : 0.0f));
        Fin->SetRelativeScale3D(bVertical ? FVector(0.30f, 0.05f, 0.20f) : FVector(0.30f, 0.20f, 0.05f));
        Fin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if (CubeMesh.Succeeded()) Fin->SetStaticMesh(CubeMesh.Object);
        FinMeshes.Add(Fin);
    }

    ExhaustMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MissileExhaust"));
    ExhaustMesh->SetupAttachment(Collision);
    ExhaustMesh->SetRelativeLocation(FVector(-66.0f, 0.0f, 0.0f));
    ExhaustMesh->SetRelativeScale3D(FVector(0.72f, 0.28f, 0.28f));
    ExhaustMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (SphereMesh.Succeeded()) ExhaustMesh->SetStaticMesh(SphereMesh.Object);

    ExhaustLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ExhaustLight"));
    ExhaustLight->SetupAttachment(Collision);
    ExhaustLight->SetRelativeLocation(FVector(-58.0f, 0.0f, 0.0f));
    ExhaustLight->SetLightColor(FLinearColor(1.0f, 0.18f, 0.025f));
    ExhaustLight->SetIntensity(24000.0f);
    ExhaustLight->SetAttenuationRadius(1150.0f);
    ExhaustLight->SetCastShadows(false);

    FlightAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("FlightAudio"));
    FlightAudio->SetupAttachment(Collision);
    FlightAudio->bAutoActivate = false;
    FlightAudio->bAllowSpatialization = true;
    FlightAudio->bOverrideAttenuation = true;
    FlightAudio->AttenuationOverrides.bAttenuate = true;
    FlightAudio->AttenuationOverrides.AttenuationShapeExtents = FVector(850.0f, 0.0f, 0.0f);
    FlightAudio->AttenuationOverrides.FalloffDistance = 11000.0f;

    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
    ProjectileMovement->UpdatedComponent = Collision;
    ProjectileMovement->InitialSpeed = MissileSpeed;
    ProjectileMovement->MaxSpeed = MissileSpeed;
    ProjectileMovement->ProjectileGravityScale = 0.0f;
    ProjectileMovement->bRotationFollowsVelocity = true;
    ProjectileMovement->bShouldBounce = false;
}

void AFieldMissile::BeginPlay()
{
    Super::BeginPlay();
    PreviousLocation = GetActorLocation();
    if (GetOwner()) Collision->IgnoreActorWhenMoving(GetOwner(), true);

    const TCHAR* BodyMaterialPath = TeamId == 0
        ? TEXT("/Game/Art/Materials/M_PC_ChampagneGold.M_PC_ChampagneGold")
        : TEXT("/Game/Art/Materials/M_PC_BronzeBrown.M_PC_BronzeBrown");
    if (UMaterialInterface* BodyMaterial = LoadObject<UMaterialInterface>(nullptr, BodyMaterialPath))
    {
        BodyMesh->SetMaterial(0, BodyMaterial);
        for (UStaticMeshComponent* Fin : FinMeshes) Fin->SetMaterial(0, BodyMaterial);
    }
    if (UMaterialInstanceDynamic* NoseMaterial = NoseMesh->CreateAndSetMaterialInstanceDynamic(0))
        NoseMaterial->SetVectorParameterValue(TEXT("Color"), TeamId == 0
            ? FLinearColor(0.12f, 0.48f, 0.58f) : FLinearColor(1.8f, 0.01f, 0.04f));
    if (UMaterialInstanceDynamic* ExhaustMaterial = ExhaustMesh->CreateAndSetMaterialInstanceDynamic(0))
        ExhaustMaterial->SetVectorParameterValue(TEXT("Color"), TeamId == 0
            ? FLinearColor(2.5f, 0.16f, 0.015f) : FLinearColor(3.2f, 0.01f, 0.025f));
    ExhaustLight->SetLightColor(TeamId == 0
        ? FLinearColor(1.0f, 0.18f, 0.025f) : FLinearColor(1.0f, 0.0f, 0.04f));
    FlightAudio->SetSound(LoadObject<USoundBase>(nullptr,
        TEXT("/Game/Audio/Kenney/spaceEngineSmall_001.spaceEngineSmall_001")));
    FlightAudio->SetVolumeMultiplier(0.44f);
    FlightAudio->SetPitchMultiplier(1.08f);
    FlightAudio->Play();

    if (TeamId != 0)
    {
        if (const AFieldRobot* ThreatenedRobot = Cast<AFieldRobot>(HomingTargetActor.Get()))
        {
            if (ThreatenedRobot->GetTeamId() == 0)
            {
                if (USoundBase* AlertSound = LoadObject<USoundBase>(nullptr,
                    TEXT("/Game/Audio/Kenney/forceField_000.forceField_000")))
                {
                    UGameplayStatics::PlaySound2D(this, AlertSound, 0.68f, 0.72f);
                }
                UE_LOG(LogTemp, Display, TEXT("Missile launch alert: target=%s"), *ThreatenedRobot->GetName());
            }
        }
    }
}

void AFieldMissile::ConfigureMissile(const float NewDamage, const int32 NewTeamId,
    const float NewMaximumRange, const float NewSpeed, USceneComponent* HomingTarget)
{
    Damage = NewDamage;
    TeamId = NewTeamId;
    MaximumRange = NewMaximumRange;
    MissileSpeed = NewSpeed;
    ProjectileMovement->InitialSpeed = MissileSpeed;
    ProjectileMovement->MaxSpeed = MissileSpeed;
    ProjectileMovement->Velocity = GetActorForwardVector() * MissileSpeed;
    if (HomingTarget)
    {
        ProjectileMovement->bIsHomingProjectile = true;
        ProjectileMovement->HomingTargetComponent = HomingTarget;
        ProjectileMovement->HomingAccelerationMagnitude = MissileSpeed * 2.2f;
        HomingTargetActor = HomingTarget->GetOwner();
    }
    ProjectileMovement->Activate(true);
}

void AFieldMissile::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const FVector CurrentLocation = GetActorLocation();
    DistanceTravelled += FVector::Distance(CurrentLocation, PreviousLocation);
    DrawDebugLine(GetWorld(), PreviousLocation, CurrentLocation,
        TeamId == 0 ? FColor(255, 80, 4) : FColor(255, 4, 24), false, 0.22f, 0, 11.0f);

    FHitResult SweptHit;
    FCollisionQueryParams SweepParams(SCENE_QUERY_STAT(MissileSafetySweep), true, this);
    SweepParams.AddIgnoredActor(this);
    if (GetOwner()) SweepParams.AddIgnoredActor(GetOwner());
    if (!PreviousLocation.Equals(CurrentLocation, 0.1f)
        && GetWorld()->SweepSingleByChannel(SweptHit, PreviousLocation, CurrentLocation, FQuat::Identity,
            ECC_Visibility, FCollisionShape::MakeSphere(28.0f), SweepParams)
        && IsValid(SweptHit.GetActor()) && !IsFriendlyActor(SweptHit.GetActor()))
    {
        Explode(SweptHit.GetActor(), SweptHit.ImpactPoint);
        return;
    }

    if (AActor* Target = HomingTargetActor.Get())
    {
        if (!IsFriendlyActor(Target) && FVector::DistSquared(CurrentLocation, Target->GetActorLocation()) <= FMath::Square(260.0f))
        {
            Explode(Target, CurrentLocation);
            return;
        }
    }
    PreviousLocation = CurrentLocation;

    const float Pulse = 0.88f + FMath::Sin(GetGameTimeSinceCreation() * 34.0f) * 0.12f;
    ExhaustMesh->SetRelativeScale3D(FVector(0.72f * Pulse, 0.28f, 0.28f));
    ExhaustLight->SetIntensity(19000.0f + Pulse * 7000.0f);
    if (DistanceTravelled >= MaximumRange && !bExploded)
    {
        ACombatImpactEffect::SpawnEffect(GetWorld(), CurrentLocation,
            TeamId == 0 ? FLinearColor(1.0f, 0.22f, 0.025f) : FLinearColor(1.0f, 0.01f, 0.06f), 260.0f);
        Destroy();
    }
}

void AFieldMissile::HandleImpact(UPrimitiveComponent* HitComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
    if (bExploded || OtherActor == GetOwner()) return;
    FVector ImpactLocation = FVector(Hit.ImpactPoint);
    if (ImpactLocation.IsNearlyZero()) ImpactLocation = GetActorLocation();
    Explode(OtherActor, ImpactLocation);
}

bool AFieldMissile::IsFriendlyActor(const AActor* Actor) const
{
    if (const AFieldRobot* Robot = Cast<AFieldRobot>(Actor)) return Robot->GetTeamId() == TeamId;
    if (const APowerRelay* Relay = Cast<APowerRelay>(Actor)) return Relay->GetTeamId() == TeamId;
    if (Cast<AEnemyTurret>(Actor) || Cast<AEnemyCommandCore>(Actor)) return TeamId != 0;
    return false;
}

void AFieldMissile::Explode(AActor* DirectHitActor, const FVector& ImpactLocation)
{
    bExploded = true;
    UE_LOG(LogTemp, Display, TEXT("Field missile impact: target=%s distance=%.0f"),
        DirectHitActor ? *DirectHitActor->GetName() : TEXT("world"), DistanceTravelled);
    ProjectileMovement->StopMovementImmediately();
    if (IsValid(DirectHitActor) && !IsFriendlyActor(DirectHitActor))
    {
        UGameplayStatics::ApplyDamage(DirectHitActor, Damage, GetInstigatorController(), this,
            UDamageType::StaticClass());
    }
    ACombatImpactEffect::SpawnEffect(GetWorld(), ImpactLocation,
        TeamId == 0 ? FLinearColor(1.0f, 0.18f, 0.02f) : FLinearColor(1.0f, 0.01f, 0.07f),
        680.0f, true);
    Destroy();
}
