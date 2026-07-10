#include "Progression/ProgressionSubsystem.h"

bool UProgressionSubsystem::UnlockTech(const FName TechId)
{
    if (TechId.IsNone() || UnlockedTech.Contains(TechId)) return false;
    UnlockedTech.Add(TechId);
    OnTechUnlocked.Broadcast(TechId);
    return true;
}

bool UProgressionSubsystem::IsTechUnlocked(const FName TechId) const
{
    return UnlockedTech.Contains(TechId);
}

TArray<FName> UProgressionSubsystem::GetUnlockedTech() const
{
    return UnlockedTech.Array();
}
