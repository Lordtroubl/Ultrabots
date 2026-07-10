#include "Power/PowerRelay.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Power/PowerComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

APowerRelay::APowerRelay()
{
    PrimaryActorTick.bCanEverTick = false;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    MastMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MastMesh"));
    MastMesh->SetupAttachment(RootComponent);
    MastMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 130.0f));
    MastMesh->SetRelativeScale3D(FVector(0.22f, 0.22f, 2.6f));
    if (CylinderMesh.Succeeded()) MastMesh->SetStaticMesh(CylinderMesh.Object);

    EmitterMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EmitterMesh"));
    EmitterMesh->SetupAttachment(RootComponent);
    EmitterMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 275.0f));
    EmitterMesh->SetRelativeScale3D(FVector(0.38f));
    EmitterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (SphereMesh.Succeeded()) EmitterMesh->SetStaticMesh(SphereMesh.Object);

    StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
    StatusLight->SetupAttachment(EmitterMesh);
    StatusLight->SetAttenuationRadius(550.0f);
    StatusLight->SetIntensity(500.0f);
    StatusLight->SetCastShadows(false);

    Power = CreateDefaultSubobject<UPowerComponent>(TEXT("Power"));
    Power->SetPowerRole(EPowerRole::Connector);
    Power->SetEnabled(false);
}

void APowerRelay::BeginPlay()
{
    Super::BeginPlay();
    CurrentHealth = MaximumHealth;
    if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Art/Materials/M_PC_ConcreteGray.M_PC_ConcreteGray")))
    {
        MastMesh->SetMaterial(0, Material);
        EmitterMesh->SetMaterial(0, Material);
    }
}

float APowerRelay::TakeDamage(const float DamageAmount, const FDamageEvent& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    const float Applied = FMath::Max(0.0f, DamageAmount);
    CurrentHealth = FMath::Max(0.0f, CurrentHealth - Applied);
    if (CurrentHealth <= 0.0f)
    {
        SetRelayPowered(false);
        Destroy();
    }
    return Applied;
}

void APowerRelay::ConfigureRelay(const FName NewGridId, const int32 NewTeamId)
{
    Power->SetGridId(NewGridId);
    TeamId = NewTeamId;
    RefreshStatusVisuals();
}

void APowerRelay::SetRelayPowered(const bool bNewPowered)
{
    bPowered = bNewPowered;
    Power->SetEnabled(bPowered);
    RefreshStatusVisuals();
}

void APowerRelay::RestoreHealth(const float NewHealth)
{
    CurrentHealth = FMath::Clamp(NewHealth, 0.0f, MaximumHealth);
    if (CurrentHealth <= 0.0f) Destroy();
}

void APowerRelay::RefreshStatusVisuals()
{
    const bool bFriendly = TeamId == 0;
    const FLinearColor StatusColor = bFriendly
        ? (bPowered ? FLinearColor(0.0f, 0.85f, 1.0f) : FLinearColor(1.0f, 0.48f, 0.04f))
        : (bPowered ? FLinearColor(1.0f, 0.02f, 0.12f) : FLinearColor(0.42f, 0.0f, 0.02f));
    StatusLight->SetLightColor(StatusColor);
    StatusLight->SetIntensity(bPowered ? 4200.0f : 450.0f);
}

FName APowerRelay::GetGridId() const
{
    return Power->GetGridId();
}
