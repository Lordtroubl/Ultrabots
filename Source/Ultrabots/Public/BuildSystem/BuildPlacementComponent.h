#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BuildPlacementComponent.generated.h"

UCLASS(ClassGroup=(Ultrabots), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class ULTRABOTS_API UBuildPlacementComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UBuildPlacementComponent();

    UFUNCTION(BlueprintPure, Category="Building")
    FVector SnapLocationToGrid(FVector WorldLocation) const;

    UFUNCTION(BlueprintPure, Category="Building")
    FRotator SnapRotation(FRotator WorldRotation) const;

    UFUNCTION(BlueprintCallable, Category="Building")
    bool ValidatePlacement(AActor* PreviewActor, FText& FailureReason) const;

protected:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Building", meta=(ClampMin="1.0"))
    float GridSize = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Building", meta=(ClampMin="1.0", ClampMax="360.0"))
    float RotationStepDegrees = 90.0f;
};
