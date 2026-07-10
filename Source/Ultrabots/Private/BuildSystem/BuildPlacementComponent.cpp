#include "BuildSystem/BuildPlacementComponent.h"
#include "GameFramework/Actor.h"

UBuildPlacementComponent::UBuildPlacementComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

FVector UBuildPlacementComponent::SnapLocationToGrid(const FVector WorldLocation) const
{
    return FVector(
        FMath::GridSnap(WorldLocation.X, GridSize),
        FMath::GridSnap(WorldLocation.Y, GridSize),
        FMath::GridSnap(WorldLocation.Z, GridSize));
}

FRotator UBuildPlacementComponent::SnapRotation(const FRotator WorldRotation) const
{
    return FRotator(0.0, FMath::GridSnap(WorldRotation.Yaw, RotationStepDegrees), 0.0);
}

bool UBuildPlacementComponent::ValidatePlacement(AActor* PreviewActor, FText& FailureReason) const
{
    if (!IsValid(PreviewActor))
    {
        FailureReason = NSLOCTEXT("Ultrabots", "MissingPreview", "No building preview is active.");
        return false;
    }

    // Collision and connection-specific rules are intentionally layered on in Blueprint or subclasses.
    FailureReason = FText::GetEmpty();
    return true;
}
