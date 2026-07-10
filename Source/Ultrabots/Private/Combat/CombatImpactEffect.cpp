#include "Combat/CombatImpactEffect.h"

#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "UObject/ConstructorHelpers.h"

ACombatImpactEffect::ACombatImpactEffect()
{
    PrimaryActorTick.bCanEverTick = true;
    SetActorEnableCollision(false);

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

    FlashMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FlashMesh"));
    FlashMesh->SetupAttachment(SceneRoot);
    FlashMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (SphereMesh.Succeeded()) FlashMesh->SetStaticMesh(SphereMesh.Object);

    ShockwaveMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShockwaveMesh"));
    ShockwaveMesh->SetupAttachment(SceneRoot);
    ShockwaveMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (CylinderMesh.Succeeded()) ShockwaveMesh->SetStaticMesh(CylinderMesh.Object);

    for (int32 SparkIndex = 0; SparkIndex < 10; ++SparkIndex)
    {
        UStaticMeshComponent* Spark = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("ImpactSpark_%02d"), SparkIndex));
        Spark->SetupAttachment(SceneRoot);
        Spark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if (CubeMesh.Succeeded()) Spark->SetStaticMesh(CubeMesh.Object);
        SparkMeshes.Add(Spark);
    }

    ImpactLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ImpactLight"));
    ImpactLight->SetupAttachment(SceneRoot);
    ImpactLight->SetCastShadows(false);

    ImpactAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("ImpactAudio"));
    ImpactAudio->SetupAttachment(SceneRoot);
    ImpactAudio->bAutoActivate = false;
    ImpactAudio->bAllowSpatialization = true;
    ImpactAudio->bOverrideAttenuation = true;
    ImpactAudio->AttenuationOverrides.bAttenuate = true;
    ImpactAudio->AttenuationOverrides.AttenuationShapeExtents = FVector(1000.0f, 0.0f, 0.0f);
    ImpactAudio->AttenuationOverrides.FalloffDistance = 13000.0f;
}

void ACombatImpactEffect::ConfigureEffect(const FLinearColor& NewColor, const float NewRadius,
    const bool bNewHeavyImpact)
{
    EffectRadius = FMath::Max(80.0f, NewRadius);
    bHeavyImpact = bNewHeavyImpact;
    Lifetime = bHeavyImpact ? 2.05f : 0.52f;

    if (UMaterialInstanceDynamic* FlashMaterial = FlashMesh->CreateAndSetMaterialInstanceDynamic(0))
        FlashMaterial->SetVectorParameterValue(TEXT("Color"), NewColor * 1.8f);
    if (UMaterialInstanceDynamic* ShockMaterial = ShockwaveMesh->CreateAndSetMaterialInstanceDynamic(0))
        ShockMaterial->SetVectorParameterValue(TEXT("Color"), NewColor * 0.75f);
    for (UStaticMeshComponent* Spark : SparkMeshes)
    {
        if (UMaterialInstanceDynamic* SparkMaterial = Spark->CreateAndSetMaterialInstanceDynamic(0))
            SparkMaterial->SetVectorParameterValue(TEXT("Color"), NewColor * 1.35f);
    }

    ImpactLight->SetLightColor(NewColor);
    ImpactLight->SetIntensity(bHeavyImpact ? 32000.0f : 14000.0f);
    ImpactLight->SetAttenuationRadius(EffectRadius * 2.4f);
    const TCHAR* ImpactSoundPath = bHeavyImpact
        ? TEXT("/Game/Audio/Kenney/explosionCrunch_004.explosionCrunch_004")
        : TEXT("/Game/Audio/Kenney/impactMetal_002.impactMetal_002");
    ImpactAudio->SetSound(LoadObject<USoundBase>(nullptr, ImpactSoundPath));
    ImpactAudio->SetVolumeMultiplier(bHeavyImpact ? 0.82f : 0.48f);
    ImpactAudio->SetPitchMultiplier(bHeavyImpact ? 0.88f : FMath::FRandRange(0.92f, 1.08f));
    ImpactAudio->Play();
}

ACombatImpactEffect* ACombatImpactEffect::SpawnEffect(UWorld* World, const FVector& Location,
    const FLinearColor& Color, const float Radius, const bool bHeavyImpact)
{
    if (!World) return nullptr;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ACombatImpactEffect* Effect = World->SpawnActor<ACombatImpactEffect>(StaticClass(), Location,
        FRotator::ZeroRotator, Params);
    if (Effect) Effect->ConfigureEffect(Color, Radius, bHeavyImpact);
    return Effect;
}

void ACombatImpactEffect::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Age += DeltaSeconds;
    const float Alpha = FMath::Clamp(Age / Lifetime, 0.0f, 1.0f);
    const float BurstCurve = FMath::Sin(Alpha * PI);
    const float RadiusScale = EffectRadius / 100.0f;

    FlashMesh->SetRelativeScale3D(FVector(FMath::Max(0.01f, RadiusScale * 0.42f * BurstCurve)));
    FlashMesh->SetVisibility(Alpha < 0.70f);
    ShockwaveMesh->SetRelativeScale3D(FVector(
        FMath::Lerp(0.08f, RadiusScale, Alpha), FMath::Lerp(0.08f, RadiusScale, Alpha), 0.025f));
    ShockwaveMesh->SetVisibility(Alpha < 0.86f);

    for (int32 SparkIndex = 0; SparkIndex < SparkMeshes.Num(); ++SparkIndex)
    {
        UStaticMeshComponent* Spark = SparkMeshes[SparkIndex];
        const float Angle = 2.0f * PI * SparkIndex / SparkMeshes.Num() + (SparkIndex % 2) * 0.17f;
        const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
        const float Travel = EffectRadius * Alpha * (0.62f + 0.06f * (SparkIndex % 4));
        const float Lift = FMath::Sin(Alpha * PI) * EffectRadius * (0.22f + 0.025f * (SparkIndex % 3));
        Spark->SetRelativeLocation(Direction * Travel + FVector(0.0f, 0.0f, Lift));
        Spark->SetRelativeRotation(Direction.Rotation());
        Spark->SetRelativeScale3D(FVector(0.34f, 0.045f, 0.045f) * (1.0f - Alpha));
    }

    ImpactLight->SetIntensity((bHeavyImpact ? 32000.0f : 14000.0f) * FMath::Square(1.0f - Alpha));
    if (Age >= Lifetime) Destroy();
}
