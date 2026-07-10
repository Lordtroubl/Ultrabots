#include "Power/PowerGenerator.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Power/PowerComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

APowerGenerator::APowerGenerator()
{
    PrimaryActorTick.bCanEverTick = true;
    GeneratorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GeneratorMesh"));
    GeneratorMesh->SetupAttachment(RootComponent);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (CylinderMesh.Succeeded())
    {
        GeneratorMesh->SetStaticMesh(CylinderMesh.Object);
        GeneratorMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 125.0f));
        GeneratorMesh->SetRelativeScale3D(FVector(1.5f, 1.5f, 2.5f));
    }

    StatusLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StatusLight"));
    StatusLight->SetupAttachment(GeneratorMesh);
    StatusLight->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f));
    StatusLight->SetLightColor(FLinearColor(0.0f, 0.8f, 1.0f));
    StatusLight->SetIntensity(8500.0f);
    StatusLight->SetAttenuationRadius(900.0f);
    StatusLight->SetCastShadows(false);

    Power = CreateDefaultSubobject<UPowerComponent>(TEXT("Power"));
    Power->SetPowerRole(EPowerRole::Generator);
}

void APowerGenerator::BeginPlay()
{
    Super::BeginPlay();
    if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Art/Materials/M_PC_ChampagneGold.M_PC_ChampagneGold")))
    {
        GeneratorMesh->SetMaterial(0, Material);
    }
}

void APowerGenerator::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Power->SetGeneratedPowerMW(MaximumOutputMW * OutputPercent);
}

void APowerGenerator::SetOutputPercent(const float NewOutputPercent)
{
    OutputPercent = FMath::Clamp(NewOutputPercent, 0.0f, 1.0f);
}

void APowerGenerator::SetMaximumOutputMW(const float NewMaximumOutputMW)
{
    MaximumOutputMW = FMath::Max(0.0f, NewMaximumOutputMW);
}
