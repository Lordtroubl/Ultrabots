#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ResourceNode.generated.h"

class UItemDefinitionDataAsset;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class ULTRABOTS_API AResourceNode : public AActor
{
    GENERATED_BODY()

public:
    AResourceNode();

    UFUNCTION(BlueprintCallable, Category="Resource")
    int32 Extract(int32 RequestedQuantity);

    UFUNCTION(BlueprintPure, Category="Resource")
    bool IsDepleted() const { return bInfiniteResource == false && RemainingQuantity <= 0; }

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Resource")
    TObjectPtr<UItemDefinitionDataAsset> ResourceItem;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category="Resource", meta=(ClampMin="0"))
    int32 RemainingQuantity = 10000;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Resource")
    bool bInfiniteResource = false;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Resource")
    TObjectPtr<UStaticMeshComponent> Mesh;
};
