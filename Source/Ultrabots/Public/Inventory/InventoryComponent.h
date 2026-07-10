#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/ItemStack.h"
#include "InventoryComponent.generated.h"

class UItemDefinitionDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FInventoryChangedSignature);

UCLASS(ClassGroup=(Ultrabots), BlueprintType, Blueprintable, meta=(BlueprintSpawnableComponent))
class ULTRABOTS_API UInventoryComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UInventoryComponent();

    UFUNCTION(BlueprintCallable, Category="Inventory")
    int32 AddItem(UItemDefinitionDataAsset* Item, int32 Quantity);

    UFUNCTION(BlueprintCallable, Category="Inventory")
    int32 RemoveItem(UItemDefinitionDataAsset* Item, int32 Quantity);

    UFUNCTION(BlueprintPure, Category="Inventory")
    int32 GetItemQuantity(UItemDefinitionDataAsset* Item) const;

    UFUNCTION(BlueprintPure, Category="Inventory")
    bool HasItems(const TArray<FItemStack>& RequiredItems) const;

    UFUNCTION(BlueprintCallable, Category="Inventory")
    bool ConsumeItems(const TArray<FItemStack>& RequiredItems);

    UFUNCTION(BlueprintPure, Category="Inventory")
    TArray<FItemStack> GetStacks() const { return Stacks; }

    UPROPERTY(BlueprintAssignable, Category="Inventory")
    FInventoryChangedSignature OnInventoryChanged;

protected:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category="Inventory", meta=(ClampMin="1"))
    int32 MaxSlots = 24;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Inventory")
    TArray<FItemStack> Stacks;
};
