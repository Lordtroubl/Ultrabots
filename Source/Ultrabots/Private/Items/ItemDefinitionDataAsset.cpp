#include "Items/ItemDefinitionDataAsset.h"

FPrimaryAssetId UItemDefinitionDataAsset::GetPrimaryAssetId() const
{
    return FPrimaryAssetId(TEXT("Item"), ItemId.IsNone() ? GetFName() : ItemId);
}
