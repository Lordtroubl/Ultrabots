#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ProgressionSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTechUnlockedSignature, FName, TechId);

UCLASS(BlueprintType)
class ULTRABOTS_API UProgressionSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="Progression")
    bool UnlockTech(FName TechId);

    UFUNCTION(BlueprintPure, Category="Progression")
    bool IsTechUnlocked(FName TechId) const;

    UFUNCTION(BlueprintPure, Category="Progression")
    TArray<FName> GetUnlockedTech() const;

    UPROPERTY(BlueprintAssignable, Category="Progression")
    FTechUnlockedSignature OnTechUnlocked;

private:
    UPROPERTY(SaveGame)
    TSet<FName> UnlockedTech;
};
