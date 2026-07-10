#include "Resources/ResourceNode.h"
#include "Components/StaticMeshComponent.h"
#include "Items/ItemDefinitionDataAsset.h"

AResourceNode::AResourceNode()
{
    PrimaryActorTick.bCanEverTick = false;
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    SetRootComponent(Mesh);
}

int32 AResourceNode::Extract(const int32 RequestedQuantity)
{
    if (RequestedQuantity <= 0 || !IsValid(ResourceItem)) return 0;
    if (bInfiniteResource) return RequestedQuantity;

    const int32 Extracted = FMath::Min(RequestedQuantity, RemainingQuantity);
    RemainingQuantity -= Extracted;
    return Extracted;
}
