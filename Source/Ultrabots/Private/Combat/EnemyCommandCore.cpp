#include "Combat/EnemyCommandCore.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AEnemyCommandCore::AEnemyCommandCore()
{
    PrimaryActorTick.bCanEverTick = false;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    CoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoreMesh"));
    SetRootComponent(CoreMesh);
    CoreMesh->SetRelativeScale3D(FVector(2.6f, 2.6f, 3.8f));
    CoreMesh->SetCollisionProfileName(TEXT("BlockAll"));
    if (CylinderMesh.Succeeded()) CoreMesh->SetStaticMesh(CylinderMesh.Object);

    CrownMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrownMesh"));
    CrownMesh->SetupAttachment(CoreMesh);
    CrownMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 68.0f));
    CrownMesh->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.34f));
    CrownMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (SphereMesh.Succeeded()) CrownMesh->SetStaticMesh(SphereMesh.Object);

    CoreLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CoreLight"));
    CoreLight->SetupAttachment(CrownMesh);
    CoreLight->SetLightColor(FLinearColor(1.0f, 0.0f, 0.22f));
    CoreLight->SetIntensity(14000.0f);
    CoreLight->SetAttenuationRadius(1500.0f);
    CoreLight->SetCastShadows(true);
}

void AEnemyCommandCore::BeginPlay()
{
    Super::BeginPlay();
    CurrentHealth = MaximumHealth;
    UMaterialInterface* EnemyMaterial = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Art/Materials/M_PC_BronzeBrown.M_PC_BronzeBrown"));
    for (UStaticMeshComponent* Mesh : { CoreMesh.Get(), CrownMesh.Get() })
    {
        if (EnemyMaterial)
        {
            Mesh->SetMaterial(0, EnemyMaterial);
        }
    }
}

float AEnemyCommandCore::TakeDamage(const float DamageAmount, const FDamageEvent& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    const float Applied = FMath::Max(0.0f, DamageAmount);
    CurrentHealth = FMath::Max(0.0f, CurrentHealth - Applied);
    CoreLight->SetIntensity(5000.0f + 9000.0f * GetHealthRatio());
    if (CurrentHealth <= 0.0f) Destroy();
    return Applied;
}
