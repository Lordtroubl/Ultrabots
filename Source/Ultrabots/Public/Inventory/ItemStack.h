#pragma once

#include "CoreMinimal.h"
#include "ItemStack.generated.h"

class UItemDefinitionDataAsset;

USTRUCT(BlueprintType)
struct ULTRABOTS_API FItemStack
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Inventory")
    TObjectPtr<UItemDefinitionDataAsset> Item = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Inventory", meta=(ClampMin="0"))
    int32 Quantity = 0;

    bool IsValid() const { return Item != nullptr && Quantity > 0; }
};
