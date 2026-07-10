#include "BuildSystem/BuildableActor.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"

ABuildableActor::ABuildableActor()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

    PlacementBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("PlacementBounds"));
    PlacementBounds->SetupAttachment(SceneRoot);
    PlacementBounds->SetBoxExtent(FVector(50.0));
    PlacementBounds->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void ABuildableActor::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    if (!BuildableId.IsValid())
    {
        BuildableId = FGuid::NewGuid();
    }
}

bool ABuildableActor::CanBeDemolished_Implementation() const
{
    return true;
}

void ABuildableActor::OnConstructionCompleted_Implementation()
{
}
