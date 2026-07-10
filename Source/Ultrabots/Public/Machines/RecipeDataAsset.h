#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Inventory/ItemStack.h"
#include "RecipeDataAsset.generated.h"

UCLASS(BlueprintType)
class ULTRABOTS_API URecipeDataAsset : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Recipe")
    FName RecipeId;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Recipe")
    FText DisplayName;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Recipe")
    TArray<FItemStack> Inputs;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Recipe")
    TArray<FItemStack> Outputs;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Recipe", meta=(ClampMin="0.01", Units="s"))
    float ProcessingTimeSeconds = 2.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Recipe", meta=(ClampMin="0.0"))
    float RequiredPowerMW = 1.0f;
};
