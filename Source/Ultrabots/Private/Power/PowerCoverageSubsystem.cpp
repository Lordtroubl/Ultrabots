#include "Power/PowerCoverageSubsystem.h"

#include "EngineUtils.h"
#include "Power/PowerGenerator.h"
#include "Power/PowerRelay.h"
#include "Robots/FieldRobot.h"

void UPowerCoverageSubsystem::Tick(const float DeltaTime)
{
    UpdateAccumulator += DeltaTime;
    if (UpdateAccumulator < UpdateInterval) return;
    UpdateAccumulator = 0.0f;
    EvaluateCoverage();
}

TStatId UPowerCoverageSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UPowerCoverageSubsystem, STATGROUP_Tickables);
}

void UPowerCoverageSubsystem::EvaluateCoverage()
{
    UWorld* World = GetWorld();
    if (!World) return;

    TArray<APowerGenerator*> Generators;
    TArray<APowerRelay*> Relays;
    for (TActorIterator<APowerGenerator> It(World); It; ++It) Generators.Add(*It);
    for (TActorIterator<APowerRelay> It(World); It; ++It)
    {
        It->SetRelayPowered(false);
        Relays.Add(*It);
    }

    bool bChanged = true;
    int32 PassesRemaining = Relays.Num() + 1;
    while (bChanged && PassesRemaining-- > 0)
    {
        bChanged = false;
        for (APowerRelay* Candidate : Relays)
        {
            if (Candidate->IsRelayPowered()) continue;

            bool bReceivesPower = false;
            for (const APowerGenerator* Generator : Generators)
            {
                if (Generator->GetAvailableOutputMW() <= KINDA_SMALL_NUMBER
                    || Generator->GetPowerComponent()->GetGridId() != Candidate->GetGridId())
                {
                    continue;
                }
                if (FVector::Dist2D(Generator->GetActorLocation(), Candidate->GetActorLocation())
                    <= Candidate->GetMaximumLinkDistance())
                {
                    bReceivesPower = true;
                    break;
                }
            }

            if (!bReceivesPower)
            {
                for (const APowerRelay* Source : Relays)
                {
                    if (!Source->IsRelayPowered() || Source == Candidate || Source->GetGridId() != Candidate->GetGridId()) continue;
                    const float LinkDistance = FMath::Min(Source->GetMaximumLinkDistance(), Candidate->GetMaximumLinkDistance());
                    if (FVector::Dist2D(Source->GetActorLocation(), Candidate->GetActorLocation()) <= LinkDistance)
                    {
                        bReceivesPower = true;
                        break;
                    }
                }
            }

            if (bReceivesPower)
            {
                Candidate->SetRelayPowered(true);
                bChanged = true;
            }
        }
    }

    for (TActorIterator<AFieldRobot> It(World); It; ++It)
    {
        AFieldRobot* Robot = *It;
        bool bCovered = false;
        for (const APowerGenerator* Generator : Generators)
        {
            if (Generator->GetAvailableOutputMW() > KINDA_SMALL_NUMBER
                && Generator->GetPowerComponent()->GetGridId() == Robot->GetTeamGridId()
                && FVector::Dist2D(Generator->GetActorLocation(), Robot->GetActorLocation()) <= Generator->GetCoverageRadius())
            {
                bCovered = true;
                break;
            }
        }

        if (!bCovered)
        {
            for (const APowerRelay* Relay : Relays)
            {
                if (Relay->IsRelayPowered() && Relay->GetGridId() == Robot->GetTeamGridId()
                    && FVector::Dist2D(Relay->GetActorLocation(), Robot->GetActorLocation()) <= Relay->GetCoverageRadius())
                {
                    bCovered = true;
                    break;
                }
            }
        }
        Robot->SetGridCoverage(bCovered);
    }
}
