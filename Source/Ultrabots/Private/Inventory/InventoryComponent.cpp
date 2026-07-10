#include "Inventory/InventoryComponent.h"
#include "Items/ItemDefinitionDataAsset.h"

UInventoryComponent::UInventoryComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

int32 UInventoryComponent::AddItem(UItemDefinitionDataAsset* Item, int32 Quantity)
{
    if (!IsValid(Item) || Quantity <= 0)
    {
        return Quantity;
    }

    int32 Remaining = Quantity;
    for (FItemStack& Stack : Stacks)
    {
        if (Stack.Item == Item && Stack.Quantity < Item->MaxStackSize)
        {
            const int32 Added = FMath::Min(Remaining, Item->MaxStackSize - Stack.Quantity);
            Stack.Quantity += Added;
            Remaining -= Added;
            if (Remaining == 0) break;
        }
    }

    while (Remaining > 0 && Stacks.Num() < MaxSlots)
    {
        FItemStack& Stack = Stacks.AddDefaulted_GetRef();
        Stack.Item = Item;
        Stack.Quantity = FMath::Min(Remaining, Item->MaxStackSize);
        Remaining -= Stack.Quantity;
    }

    if (Remaining != Quantity)
    {
        OnInventoryChanged.Broadcast();
    }
    return Remaining;
}

int32 UInventoryComponent::RemoveItem(UItemDefinitionDataAsset* Item, int32 Quantity)
{
    if (!IsValid(Item) || Quantity <= 0)
    {
        return 0;
    }

    int32 Removed = 0;
    for (int32 Index = Stacks.Num() - 1; Index >= 0 && Removed < Quantity; --Index)
    {
        FItemStack& Stack = Stacks[Index];
        if (Stack.Item == Item)
        {
            const int32 Taken = FMath::Min(Quantity - Removed, Stack.Quantity);
            Stack.Quantity -= Taken;
            Removed += Taken;
            if (Stack.Quantity == 0) Stacks.RemoveAt(Index);
        }
    }

    if (Removed > 0)
    {
        OnInventoryChanged.Broadcast();
    }
    return Removed;
}

int32 UInventoryComponent::GetItemQuantity(UItemDefinitionDataAsset* Item) const
{
    int32 Total = 0;
    for (const FItemStack& Stack : Stacks)
    {
        if (Stack.Item == Item) Total += Stack.Quantity;
    }
    return Total;
}

bool UInventoryComponent::HasItems(const TArray<FItemStack>& RequiredItems) const
{
    for (const FItemStack& Required : RequiredItems)
    {
        if (Required.IsValid() && GetItemQuantity(Required.Item) < Required.Quantity)
        {
            return false;
        }
    }
    return true;
}

bool UInventoryComponent::ConsumeItems(const TArray<FItemStack>& RequiredItems)
{
    if (!HasItems(RequiredItems)) return false;
    for (const FItemStack& Required : RequiredItems)
    {
        if (Required.IsValid()) RemoveItem(Required.Item, Required.Quantity);
    }
    return true;
}
