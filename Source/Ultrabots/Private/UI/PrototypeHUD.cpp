#include "UI/PrototypeHUD.h"

#include "Core/UltrabotsGameMode.h"
#include "Combat/EnemyCommandCore.h"
#include "Combat/EnemyTurret.h"
#include "Combat/FieldMissile.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Player/UltrabotsPlayerController.h"
#include "Power/PowerComponent.h"
#include "Power/PowerRelay.h"
#include "Power/PowerGenerator.h"
#include "Robots/FieldRobot.h"

void APrototypeHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;

    AUltrabotsPlayerController* PC = Cast<AUltrabotsPlayerController>(PlayerOwner);
    AUltrabotsGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AUltrabotsGameMode>() : nullptr;
    const float Width = Canvas->SizeX;
    const float Height = Canvas->SizeY;
    UFont* SmallFont = GEngine->GetSmallFont();
    UFont* MediumFont = GEngine->GetMediumFont();

    if (PC && PC->IsFrontEndMenuOpen())
    {
        DrawFrontEndMenu(Width, Height, SmallFont, MediumFont);
        return;
    }

    if (PC && PC->IsPauseMenuOpen())
    {
        DrawPauseMenu(Width, Height, SmallFont, MediumFont);
        return;
    }

    DrawRect(FLinearColor(0.005f, 0.015f, 0.025f, 0.86f), 22.0f, 20.0f, 330.0f, 66.0f);
    DrawText(TEXT("ULTRABOTS // RELAY FRONT"), FLinearColor(0.0f, 0.86f, 1.0f), 36.0f, 29.0f, MediumFont, 0.80f);
    if (GameMode)
    {
        DrawText(GameMode->GetObjectiveText().ToString(), FLinearColor::White, 36.0f, 56.0f, SmallFont, 0.74f);
    }

    if (PC && PC->IsTacticalView())
    {
        const float MapX = 350.0f;
        const float MapY = 148.0f;
        const float MapWidth = FMath::Max(260.0f, Width - 730.0f);
        const float MapHeight = Height - 210.0f;
        const auto WorldToMap = [MapX, MapY, MapWidth, MapHeight](const FVector& Location)
        {
            return FVector2D(
                MapX + FMath::GetMappedRangeValueClamped(FVector2D(-160934.0f, 160934.0f), FVector2D(12.0f, MapWidth - 12.0f), Location.X),
                MapY + FMath::GetMappedRangeValueClamped(FVector2D(-160934.0f, 160934.0f), FVector2D(MapHeight - 12.0f, 12.0f), Location.Y));
        };

        DrawRect(FLinearColor(0.002f, 0.018f, 0.03f, 0.94f), MapX, MapY, MapWidth, MapHeight);
        for (int32 GridIndex = 1; GridIndex < 10; ++GridIndex)
        {
            const float GridX = MapX + MapWidth * GridIndex / 10.0f;
            DrawLine(GridX, MapY, GridX, MapY + MapHeight, FLinearColor(0.0f, 0.16f, 0.22f, 0.75f), 1.0f);
        }
        for (int32 GridIndex = 1; GridIndex < 8; ++GridIndex)
        {
            const float GridY = MapY + MapHeight * GridIndex / 8.0f;
            DrawLine(MapX, GridY, MapX + MapWidth, GridY, FLinearColor(0.0f, 0.16f, 0.22f, 0.75f), 1.0f);
        }
        DrawText(TEXT("FIELD NET MATRIX // LIVE"), FLinearColor(0.0f, 0.86f, 1.0f), MapX + 14.0f, MapY + 12.0f, MediumFont, 0.78f);

        const auto DrawCoverageEllipse = [this, MapX, MapY, MapWidth, MapHeight](const FVector2D& Center, const float WorldRadius,
            const FLinearColor& Color)
        {
            const float RadiusX = WorldRadius / 321868.0f * MapWidth;
            const float RadiusY = WorldRadius / 321868.0f * MapHeight;
            FVector2D Previous(Center.X + RadiusX, Center.Y);
            for (int32 Segment = 1; Segment <= 32; ++Segment)
            {
                const float Angle = 2.0f * PI * Segment / 32.0f;
                const FVector2D Current(Center.X + FMath::Cos(Angle) * RadiusX, Center.Y + FMath::Sin(Angle) * RadiusY);
                const bool bPreviousInside = Previous.X >= MapX && Previous.X <= MapX + MapWidth
                    && Previous.Y >= MapY && Previous.Y <= MapY + MapHeight;
                const bool bCurrentInside = Current.X >= MapX && Current.X <= MapX + MapWidth
                    && Current.Y >= MapY && Current.Y <= MapY + MapHeight;
                if (bPreviousInside && bCurrentInside)
                    DrawLine(Previous.X, Previous.Y, Current.X, Current.Y, Color, 1.0f);
                Previous = Current;
            }
        };

        TArray<APowerRelay*> PoweredRelays;
        for (TActorIterator<APowerRelay> It(GetWorld()); It; ++It)
        {
            if (!It->IsRelayPowered()) continue;
            PoweredRelays.Add(*It);
            DrawCoverageEllipse(WorldToMap(It->GetActorLocation()), It->GetCoverageRadius(),
                It->GetTeamId() == 0
                    ? FLinearColor(0.0f, 0.42f, 0.55f, 0.7f)
                    : FLinearColor(0.55f, 0.01f, 0.08f, 0.7f));
        }
        for (int32 RelayIndex = 0; RelayIndex < PoweredRelays.Num(); ++RelayIndex)
        {
            for (int32 OtherIndex = RelayIndex + 1; OtherIndex < PoweredRelays.Num(); ++OtherIndex)
            {
                const APowerRelay* A = PoweredRelays[RelayIndex];
                const APowerRelay* B = PoweredRelays[OtherIndex];
                if (A->GetGridId() == B->GetGridId()
                    && FVector::DistSquared2D(A->GetActorLocation(), B->GetActorLocation())
                    <= FMath::Square(FMath::Min(A->GetMaximumLinkDistance(), B->GetMaximumLinkDistance())))
                {
                    const FVector2D From = WorldToMap(A->GetActorLocation());
                    const FVector2D To = WorldToMap(B->GetActorLocation());
                    DrawLine(From.X, From.Y, To.X, To.Y,
                        A->GetTeamId() == 0 ? FLinearColor(0.0f, 0.75f, 0.95f, 0.85f)
                            : FLinearColor(0.9f, 0.02f, 0.12f, 0.85f), 2.0f);
                }
            }
        }
        for (TActorIterator<APowerGenerator> GeneratorIt(GetWorld()); GeneratorIt; ++GeneratorIt)
        {
            const FVector2D GeneratorMarker = WorldToMap(GeneratorIt->GetActorLocation());
            DrawCoverageEllipse(GeneratorMarker, GeneratorIt->GetCoverageRadius(),
                GeneratorIt->GetPowerComponent()->GetGridId() == TEXT("PlayerGrid")
                    ? FLinearColor(0.75f, 0.55f, 0.05f, 0.75f)
                    : FLinearColor(0.6f, 0.01f, 0.08f, 0.75f));
            for (const APowerRelay* Relay : PoweredRelays)
            {
                if (GeneratorIt->GetPowerComponent()->GetGridId() == Relay->GetGridId()
                    && FVector::DistSquared2D(GeneratorIt->GetActorLocation(), Relay->GetActorLocation())
                    <= FMath::Square(Relay->GetMaximumLinkDistance()))
                {
                    const FVector2D RelayMarker = WorldToMap(Relay->GetActorLocation());
                    DrawLine(GeneratorMarker.X, GeneratorMarker.Y, RelayMarker.X, RelayMarker.Y,
                        Relay->GetTeamId() == 0 ? FLinearColor(0.85f, 0.65f, 0.08f, 0.9f)
                            : FLinearColor(0.9f, 0.02f, 0.12f, 0.9f), 2.0f);
                }
            }
        }

        DrawRect(FLinearColor(0.003f, 0.012f, 0.02f, 0.94f), 18.0f, 148.0f, 314.0f, Height - 210.0f);
        DrawText(TEXT("SITUATION COMMAND // ROSTER"), FLinearColor(0.2f, 0.9f, 1.0f), 36.0f, 164.0f, MediumFont, 0.85f);
        int32 Slot = 1;
        for (const TWeakObjectPtr<AFieldRobot>& Entry : PC->GetSquad())
        {
            if (const AFieldRobot* Robot = Entry.Get())
            {
                const bool bSelected = Slot - 1 == PC->GetSelectedSquadIndex();
                const float RowY = 202.0f + (Slot - 1) * 104.0f;
                DrawRect(bSelected ? FLinearColor(0.0f, 0.25f, 0.34f, 0.82f) : FLinearColor(0.015f, 0.04f, 0.055f, 0.9f),
                    34.0f, RowY, 282.0f, 90.0f);
                DrawText(FString::Printf(TEXT("[%d] %s"), Slot, *Robot->GetRoleDisplayName().ToString()),
                    Robot->IsOperational() ? FLinearColor(0.0f, 0.9f, 1.0f) : FLinearColor::Red,
                    46.0f, RowY + 8.0f, SmallFont, 0.82f);
                DrawText(Robot->GetOrderDisplayName().ToString(), FLinearColor(0.85f, 0.9f, 0.92f),
                    46.0f, RowY + 30.0f, SmallFont, 0.72f);
                DrawBar(46.0f, RowY + 65.0f, 166.0f, 10.0f, Robot->GetHealthRatio(),
                    FLinearColor(0.1f, 0.85f, 0.45f), TEXT("INTEGRITY"));
                DrawText(Robot->CanReceiveRemoteOrders() ? TEXT("COM: LINK") : TEXT("COM: LOST"),
                    Robot->CanReceiveRemoteOrders() ? FLinearColor(0.2f, 1.0f, 0.8f) : FLinearColor(1.0f, 0.25f, 0.08f),
                    224.0f, RowY + 60.0f, SmallFont, 0.68f);

                const FVector2D Marker = WorldToMap(Robot->GetActorLocation());
                const float MarkerSize = bSelected ? 16.0f : 11.0f;
                DrawRect(Robot->IsOperational() ? FLinearColor(0.0f, 0.9f, 1.0f) : FLinearColor::Red,
                    Marker.X - MarkerSize * 0.5f, Marker.Y - MarkerSize * 0.5f, MarkerSize, MarkerSize);
                DrawText(FString::Printf(TEXT("%d"), Slot), FLinearColor::White,
                    Marker.X + 8.0f, Marker.Y - 8.0f, SmallFont, 0.72f);

                if (bSelected && (Robot->GetCurrentOrder() == EFieldRobotOrder::GoToPosition
                    || Robot->GetCurrentOrder() == EFieldRobotOrder::Sentry
                    || Robot->GetCurrentOrder() == EFieldRobotOrder::Patrol))
                {
                    const FVector2D DestinationMarker = WorldToMap(Robot->GetOrderDestination());
                    DrawLine(Marker.X, Marker.Y, DestinationMarker.X, DestinationMarker.Y,
                        FLinearColor(0.0f, 0.9f, 1.0f, 0.55f), 1.5f);
                    DrawLine(DestinationMarker.X - 8.0f, DestinationMarker.Y,
                        DestinationMarker.X + 8.0f, DestinationMarker.Y, FLinearColor(1.0f, 0.82f, 0.18f), 2.0f);
                    DrawLine(DestinationMarker.X, DestinationMarker.Y - 8.0f,
                        DestinationMarker.X, DestinationMarker.Y + 8.0f, FLinearColor(1.0f, 0.82f, 0.18f), 2.0f);
                }
            }
            ++Slot;
        }

        for (TActorIterator<APowerRelay> It(GetWorld()); It; ++It)
        {
            const FVector2D Marker = WorldToMap(It->GetActorLocation());
            const bool bFriendlyRelay = It->GetTeamId() == 0;
            const FLinearColor RelayColor = bFriendlyRelay
                ? (It->IsRelayPowered() ? FLinearColor(0.0f, 0.9f, 1.0f) : FLinearColor(1.0f, 0.55f, 0.04f))
                : (It->IsRelayPowered() ? FLinearColor(1.0f, 0.04f, 0.14f) : FLinearColor(0.5f, 0.0f, 0.04f));
            DrawLine(Marker.X - 6.0f, Marker.Y, Marker.X + 6.0f, Marker.Y, RelayColor, 2.0f);
            DrawLine(Marker.X, Marker.Y - 6.0f, Marker.X, Marker.Y + 6.0f, RelayColor, 2.0f);
        }
        for (TActorIterator<AFieldRobot> It(GetWorld()); It; ++It)
        {
            if (It->GetTeamId() == 0) continue;
            const FVector2D Marker = WorldToMap(It->GetActorLocation());
            const FLinearColor EnemyAIColor = It->IsOperational()
                ? FLinearColor(1.0f, 0.02f, 0.14f) : FLinearColor(0.35f, 0.08f, 0.1f);
            DrawLine(Marker.X, Marker.Y - 9.0f, Marker.X + 9.0f, Marker.Y, EnemyAIColor, 2.5f);
            DrawLine(Marker.X + 9.0f, Marker.Y, Marker.X, Marker.Y + 9.0f, EnemyAIColor, 2.5f);
            DrawLine(Marker.X, Marker.Y + 9.0f, Marker.X - 9.0f, Marker.Y, EnemyAIColor, 2.5f);
            DrawLine(Marker.X - 9.0f, Marker.Y, Marker.X, Marker.Y - 9.0f, EnemyAIColor, 2.5f);
            DrawText(TEXT("AI"), EnemyAIColor, Marker.X + 11.0f, Marker.Y - 8.0f, SmallFont, 0.68f);
        }
        for (TActorIterator<APowerGenerator> It(GetWorld()); It; ++It)
        {
            const FVector2D Marker = WorldToMap(It->GetActorLocation());
            const bool bFriendlyGenerator = It->GetPowerComponent()->GetGridId() == TEXT("PlayerGrid");
            DrawRect(bFriendlyGenerator ? FLinearColor(0.95f, 0.72f, 0.15f) : FLinearColor(1.0f, 0.02f, 0.14f),
                Marker.X - 8.0f, Marker.Y - 8.0f, 16.0f, 16.0f);
        }
        for (TActorIterator<AEnemyTurret> It(GetWorld()); It; ++It)
        {
            const FVector2D Marker = WorldToMap(It->GetActorLocation());
            DrawRect(FLinearColor(1.0f, 0.05f, 0.12f), Marker.X - 5.0f, Marker.Y - 5.0f, 10.0f, 10.0f);
        }
        for (TActorIterator<AEnemyCommandCore> It(GetWorld()); It; ++It)
        {
            const FVector2D Marker = WorldToMap(It->GetActorLocation());
            DrawRect(FLinearColor(1.0f, 0.0f, 0.18f), Marker.X - 10.0f, Marker.Y - 10.0f, 20.0f, 20.0f);
        }

        if (GameMode)
        {
            DrawRect(FLinearColor(0.0f, 0.02f, 0.035f, 0.92f), Width - 355.0f, 148.0f, 330.0f, 188.0f);
            DrawText(TEXT("BASE POWER ALLOCATION"), FLinearColor(0.0f, 0.9f, 1.0f), Width - 335.0f, 164.0f, MediumFont, 0.8f);
            DrawBar(Width - 335.0f, 210.0f, 286.0f, 12.0f, GameMode->GetNetPowerAllocation(),
                FLinearColor(0.1f, 0.7f, 1.0f), TEXT("NET // F5"));
            DrawBar(Width - 335.0f, 254.0f, 286.0f, 12.0f, GameMode->GetRepairPowerAllocation(),
                FLinearColor(0.1f, 0.9f, 0.45f), TEXT("REPAIR // F6"));
            DrawBar(Width - 335.0f, 298.0f, 286.0f, 12.0f, GameMode->GetConstructionPowerAllocation(),
                FLinearColor(0.95f, 0.7f, 0.12f), TEXT("RELAY CONSTRUCTION // F7"));
        }

        DrawRect(FLinearColor(0.0f, 0.02f, 0.035f, 0.92f), Width - 355.0f, Height - 190.0f, 330.0f, 150.0f);
        DrawText(TEXT("AUTO-PROGRAMS"), FLinearColor(0.0f, 0.9f, 1.0f), Width - 335.0f, Height - 174.0f, MediumFont, 0.8f);
        DrawText(TEXT("RMB  GO TO POSITION"), FLinearColor::White, Width - 335.0f, Height - 142.0f, SmallFont, 0.78f);
        DrawText(TEXT("H HOLD   J SENTRY   P PATROL"), FLinearColor::White, Width - 335.0f, Height - 118.0f, SmallFont, 0.78f);
        DrawText(TEXT("G ENGAGE   R RETURN TO BASE"), FLinearColor::White, Width - 335.0f, Height - 94.0f, SmallFont, 0.78f);
        DrawText(TEXT("1-3 SELECT   ENTER TAKE CONTROL"), FLinearColor(0.65f, 0.8f, 0.86f), Width - 335.0f, Height - 66.0f, SmallFont, 0.72f);
    }
    else if (PC)
    {
        if (const AFieldRobot* Robot = PC->GetActiveRobot())
        {
            DrawCockpitMinimap(Robot, Width, Height, SmallFont, MediumFont);
            DrawNavigationRose(Robot, Width, SmallFont, MediumFont);

            const float PanelY = Height - 170.0f;
            DrawRect(FLinearColor(0.005f, 0.015f, 0.025f, 0.94f), 22.0f, PanelY, 340.0f, 128.0f);
            DrawText(Robot->GetRoleDisplayName().ToString(), FLinearColor(0.0f, 0.86f, 1.0f), 34.0f, PanelY + 8.0f, MediumFont, 0.76f);
            DrawText(Robot->GetWeaponDisplayName().ToString(), FLinearColor(0.9f, 0.74f, 0.18f), 180.0f, PanelY + 11.0f, SmallFont, 0.60f);
            DrawBar(34.0f, PanelY + 42.0f, 300.0f, 10.0f, Robot->GetHealthRatio(), FLinearColor(0.1f, 0.85f, 0.45f), TEXT("CHASSIS INTEGRITY"));
            DrawBar(34.0f, PanelY + 71.0f, 300.0f, 10.0f, Robot->GetBatteryRatio(), FLinearColor(0.1f, 0.65f, 1.0f), TEXT("BATTERY RESERVE"));
            DrawBar(34.0f, PanelY + 100.0f, 300.0f, 10.0f, Robot->GetOperatingPowerRatio(), FLinearColor(0.9f, 0.75f, 0.1f), TEXT("NET POWER"));
            DrawText(Robot->GetOrderDisplayName().ToString(), FLinearColor(0.65f, 0.8f, 0.86f), 34.0f, PanelY + 113.0f, SmallFont, 0.60f);
            DrawText(Robot->HasGridCoverage() ? TEXT("GRID LINK: CONNECTED") : TEXT("GRID LINK: BATTERY MODE"),
                Robot->HasGridCoverage() ? FLinearColor(0.0f, 0.9f, 1.0f) : FLinearColor(1.0f, 0.45f, 0.05f),
                Width - 202.0f, Height - 58.0f, SmallFont, 0.70f);
            if (Robot->GetRobotRole() == EFieldRobotRole::Conduit)
            {
                DrawText(FString::Printf(TEXT("RELAYS %d  //  MISSILES %d"), Robot->GetRelayCharges(), Robot->GetHeavyAmmo()), FLinearColor::White,
                    Width - 222.0f, Height - 82.0f, SmallFont, 0.66f);

                const float CaptureX = Width * 0.5f - 140.0f;
                const float CaptureY = Height * 0.5f + 94.0f;
                if (Robot->GetNodeCaptureLockoutRemaining() > 0.0f)
                {
                    DrawRect(FLinearColor(0.18f, 0.0f, 0.02f, 0.92f), CaptureX, CaptureY, 280.0f, 34.0f);
                    DrawText(FString::Printf(TEXT("INTRUSION LOCKOUT // %.1f SEC"), Robot->GetNodeCaptureLockoutRemaining()),
                        FLinearColor(1.0f, 0.16f, 0.08f), CaptureX + 42.0f, CaptureY + 9.0f, MediumFont, 0.60f);
                }
                else if (Robot->IsStealingPowerNode())
                {
                    DrawRect(FLinearColor(0.0f, 0.025f, 0.04f, 0.94f), CaptureX, CaptureY, 280.0f, 46.0f);
                    DrawText(FString::Printf(TEXT("STEALING POWER NODE // %02.0f%%"), Robot->GetNodeCaptureProgress() * 100.0f),
                        FLinearColor(1.0f, 0.72f, 0.08f), CaptureX + 43.0f, CaptureY + 6.0f, MediumFont, 0.58f);
                    DrawRect(FLinearColor(0.02f, 0.06f, 0.08f), CaptureX + 14.0f, CaptureY + 29.0f, 252.0f, 8.0f);
                    DrawRect(FLinearColor(1.0f, 0.58f, 0.04f), CaptureX + 16.0f, CaptureY + 31.0f,
                        248.0f * Robot->GetNodeCaptureProgress(), 4.0f);
                }
                else if (Robot->HasCapturablePowerNode())
                {
                    DrawRect(FLinearColor(0.0f, 0.025f, 0.04f, 0.92f), CaptureX, CaptureY, 280.0f, 34.0f);
                    DrawText(TEXT("HOSTILE POWER NODE // HOLD C TO STEAL"), FLinearColor(1.0f, 0.72f, 0.08f),
                        CaptureX + 25.0f, CaptureY + 9.0f, MediumFont, 0.57f);
                }
            }
            else if (Robot->GetRobotRole() == EFieldRobotRole::Wisp)
            {
                DrawText(FString::Printf(TEXT("SENSOR MINES: %d"), Robot->GetMineCharges()), FLinearColor::White,
                    Width - 202.0f, Height - 82.0f, SmallFont, 0.66f);
            }

            DrawRadarTargets(Robot, Width, Height, SmallFont);
            DrawDamageModel(Robot, Width, Height, SmallFont, MediumFont);
            DrawMissileAlert(Robot, Width, SmallFont, MediumFont);

            DrawRect(FLinearColor(0.004f, 0.012f, 0.02f, 0.88f), 0.0f, 0.0f, Width, 16.0f);
            DrawRect(FLinearColor(0.004f, 0.012f, 0.02f, 0.82f), 0.0f, 0.0f, 16.0f, Height);
            DrawRect(FLinearColor(0.004f, 0.012f, 0.02f, 0.82f), Width - 16.0f, 0.0f, 16.0f, Height);
            DrawLine(16.0f, Height * 0.72f, Width * 0.18f, Height * 0.56f, FLinearColor(0.0f, 0.35f, 0.45f), 2.0f);
            DrawLine(Width - 16.0f, Height * 0.72f, Width * 0.82f, Height * 0.56f, FLinearColor(0.0f, 0.35f, 0.45f), 2.0f);

            const float ReticleX = Width * 0.5f;
            const float ReticleY = Height * 0.5f;
            if (Robot->GetRobotRole() == EFieldRobotRole::Conduit)
            {
                const float LockProgress = Robot->GetMissileLockProgress();
                const bool bLocked = Robot->HasMissileLock();
                const FLinearColor ReticleColor = bLocked
                    ? FLinearColor(1.0f, 0.08f, 0.02f)
                    : (LockProgress > 0.0f ? FLinearColor(1.0f, 0.68f, 0.05f) : FLinearColor(0.0f, 0.85f, 1.0f));
                const float Gap = FMath::Lerp(38.0f, 20.0f, LockProgress);
                const float Arm = bLocked ? 18.0f : 13.0f;

                DrawLine(ReticleX - Gap - Arm, ReticleY - Gap, ReticleX - Gap, ReticleY - Gap, ReticleColor, 3.0f);
                DrawLine(ReticleX - Gap, ReticleY - Gap - Arm, ReticleX - Gap, ReticleY - Gap, ReticleColor, 3.0f);
                DrawLine(ReticleX + Gap, ReticleY - Gap - Arm, ReticleX + Gap, ReticleY - Gap, ReticleColor, 3.0f);
                DrawLine(ReticleX + Gap, ReticleY - Gap, ReticleX + Gap + Arm, ReticleY - Gap, ReticleColor, 3.0f);
                DrawLine(ReticleX - Gap - Arm, ReticleY + Gap, ReticleX - Gap, ReticleY + Gap, ReticleColor, 3.0f);
                DrawLine(ReticleX - Gap, ReticleY + Gap, ReticleX - Gap, ReticleY + Gap + Arm, ReticleColor, 3.0f);
                DrawLine(ReticleX + Gap, ReticleY + Gap, ReticleX + Gap + Arm, ReticleY + Gap, ReticleColor, 3.0f);
                DrawLine(ReticleX + Gap, ReticleY + Gap, ReticleX + Gap, ReticleY + Gap + Arm, ReticleColor, 3.0f);
                DrawRect(ReticleColor, ReticleX - 2.0f, ReticleY - 2.0f, 4.0f, 4.0f);

                const FString LockText = bLocked
                    ? TEXT("TARGET LOCK // FIRE AUTHORIZED")
                    : (LockProgress > 0.0f
                        ? FString::Printf(TEXT("ACQUIRING // %02.0f%%"), LockProgress * 100.0f)
                        : TEXT("SEEKING TARGET // FIRE INHIBITED"));
                DrawText(LockText, ReticleColor, ReticleX - 112.0f, ReticleY + 58.0f, SmallFont, 0.78f);
            }
            else
            {
                DrawRect(FLinearColor(0.0f, 0.85f, 1.0f, 0.9f), ReticleX - 1.0f, ReticleY - 8.0f, 2.0f, 16.0f);
                DrawRect(FLinearColor(0.0f, 0.85f, 1.0f, 0.9f), ReticleX - 8.0f, ReticleY - 1.0f, 16.0f, 2.0f);
            }
        }
    }

    const FString ControlText = PC && PC->IsTacticalView()
        ? TEXT("SITUATION ROOM  |  TAB / ENTER Return to cockpit  |  Mouse wheel Zoom  |  WASD Pan")
        : TEXT("COCKPIT  |  WASD Helm  |  Mouse Aim  |  LMB Fire  |  E Role Ability  |  F Recover  |  C Hold Steal Node  |  TAB Map");
    DrawText(ControlText, FLinearColor(0.65f, 0.75f, 0.8f), Width * 0.5f - 350.0f, Height - 22.0f, SmallFont, 0.70f);
}

void APrototypeHUD::DrawMenuButton(const float X, const float Y, const float Width, const float Height,
    const FString& Label, const FLinearColor& Color, UFont* Font)
{
    DrawRect(FLinearColor(0.005f, 0.025f, 0.04f, 0.94f), X, Y, Width, Height);
    DrawRect(Color, X, Y, Width, 2.0f);
    DrawRect(Color, X, Y + Height - 2.0f, Width, 2.0f);
    DrawRect(Color, X, Y, 2.0f, Height);
    DrawRect(Color, X + Width - 2.0f, Y, 2.0f, Height);
    DrawText(Label, Color, X + 28.0f, Y + 15.0f, Font, 0.78f);
}

void APrototypeHUD::DrawPauseMenu(const float ViewportWidth, const float ViewportHeight, UFont* SmallFont, UFont* MediumFont)
{
    const AUltrabotsPlayerController* PC = Cast<AUltrabotsPlayerController>(PlayerOwner);
    DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.78f), 0.0f, 0.0f, ViewportWidth, ViewportHeight);

    const float PanelW = 520.0f;
    const float PanelH = 430.0f;
    const float PanelX = ViewportWidth * 0.5f - PanelW * 0.5f;
    const float PanelY = ViewportHeight * 0.5f - PanelH * 0.5f;
    DrawRect(FLinearColor(0.002f, 0.014f, 0.024f, 0.96f), PanelX, PanelY, PanelW, PanelH);
    DrawText(TEXT("ULTRABOTS // COMMAND PAUSE"), FLinearColor(0.0f, 0.86f, 1.0f),
        PanelX + 48.0f, PanelY + 34.0f, MediumFont, 0.86f);
    DrawText(PC ? PC->GetSaveSummary() : TEXT("NO SAVED CAMPAIGN"), FLinearColor(0.72f, 0.82f, 0.86f),
        PanelX + 50.0f, PanelY + 76.0f, SmallFont, 0.74f);

    const float ButtonW = 360.0f;
    const float ButtonH = 54.0f;
    const float ButtonX = ViewportWidth * 0.5f - ButtonW * 0.5f;
    const float StartY = ViewportHeight * 0.38f;
    DrawMenuButton(ButtonX, StartY, ButtonW, ButtonH, TEXT("RESUME  //  ESC"), FLinearColor(0.0f, 0.86f, 1.0f), MediumFont);
    DrawMenuButton(ButtonX, StartY + 68.0f, ButtonW, ButtonH, TEXT("SAVE GAME  //  F9"), FLinearColor(0.95f, 0.72f, 0.12f), MediumFont);
    DrawMenuButton(ButtonX, StartY + 136.0f, ButtonW, ButtonH, TEXT("RESTART MISSION"), FLinearColor(0.25f, 0.95f, 0.65f), MediumFont);
    DrawMenuButton(ButtonX, StartY + 204.0f, ButtonW, ButtonH, TEXT("QUIT GAME"), FLinearColor(1.0f, 0.16f, 0.08f), MediumFont);

    if (PC && !PC->GetMenuStatusText().IsEmpty())
    {
        DrawText(PC->GetMenuStatusText(), FLinearColor::White, PanelX + 50.0f, PanelY + PanelH - 46.0f, SmallFont, 0.72f);
    }
}

void APrototypeHUD::DrawFrontEndMenu(const float ViewportWidth, const float ViewportHeight, UFont* SmallFont, UFont* MediumFont)
{
    const AUltrabotsPlayerController* PC = Cast<AUltrabotsPlayerController>(PlayerOwner);
    DrawRect(FLinearColor(0.0f, 0.005f, 0.012f, 0.96f), 0.0f, 0.0f, ViewportWidth, ViewportHeight);
    DrawText(TEXT("ULTRABOTS"), FLinearColor(0.0f, 0.86f, 1.0f),
        ViewportWidth * 0.5f - 138.0f, ViewportHeight * 0.22f, MediumFont, 1.42f);
    DrawText(TEXT("RELAY FRONT"), FLinearColor(0.95f, 0.72f, 0.12f),
        ViewportWidth * 0.5f - 108.0f, ViewportHeight * 0.29f, MediumFont, 0.92f);
    DrawText(TEXT("TACTICAL ROBOT COMBAT // POWER GRID WARFARE"), FLinearColor(0.72f, 0.82f, 0.86f),
        ViewportWidth * 0.5f - 215.0f, ViewportHeight * 0.36f, SmallFont, 0.78f);

    const float ButtonW = 360.0f;
    const float ButtonH = 54.0f;
    const float ButtonX = ViewportWidth * 0.5f - ButtonW * 0.5f;
    const float StartY = ViewportHeight * 0.48f;
    DrawMenuButton(ButtonX, StartY, ButtonW, ButtonH, TEXT("NEW GAME  //  N"), FLinearColor(0.0f, 0.86f, 1.0f), MediumFont);
    DrawMenuButton(ButtonX, StartY + 68.0f, ButtonW, ButtonH,
        PC && PC->HasSavedGame() ? TEXT("LOAD GAME  //  L") : TEXT("LOAD GAME  //  NO SAVE"),
        PC && PC->HasSavedGame() ? FLinearColor(0.95f, 0.72f, 0.12f) : FLinearColor(0.42f, 0.42f, 0.42f),
        MediumFont);
    DrawMenuButton(ButtonX, StartY + 136.0f, ButtonW, ButtonH, TEXT("QUIT GAME"), FLinearColor(1.0f, 0.16f, 0.08f), MediumFont);

    DrawText(PC ? PC->GetSaveSummary() : TEXT("NO SAVED CAMPAIGN"), FLinearColor(0.72f, 0.82f, 0.86f),
        ViewportWidth * 0.5f - 170.0f, StartY + 218.0f, SmallFont, 0.72f);
}

void APrototypeHUD::DrawCockpitMinimap(const AFieldRobot* ActiveRobot, const float ViewportWidth,
    const float ViewportHeight, UFont* SmallFont, UFont* MediumFont)
{
    if (!ActiveRobot || !GetWorld()) return;

    const float MapX = 22.0f;
    const float MapY = 104.0f;
    const float MapSize = FMath::Clamp(ViewportHeight * 0.21f, 130.0f, 160.0f);
    const float ContentX = MapX + 8.0f;
    const float ContentY = MapY + 24.0f;
    const float ContentSize = MapSize - 16.0f;
    const FVector2D Center(ContentX + ContentSize * 0.5f, ContentY + ContentSize * 0.5f);
    const float HalfSize = ContentSize * 0.5f - 8.0f;
    const float SensorRatio = FMath::Clamp(ActiveRobot->GetSensorIntegrity(), 0.25f, 1.0f);
    const float WorldRadius = 50000.0f * SensorRatio;

    DrawRect(FLinearColor(0.003f, 0.014f, 0.024f, 0.93f), MapX, MapY, MapSize, MapSize + 18.0f);
    DrawText(TEXT("LOCAL NAV // N-UP"), FLinearColor(0.0f, 0.86f, 1.0f),
        MapX + 8.0f, MapY + 6.0f, MediumFont, 0.56f);
    DrawRect(FLinearColor(0.002f, 0.025f, 0.038f, 0.95f), ContentX, ContentY, ContentSize, ContentSize);

    const auto DrawCircle = [this](const FVector2D& CircleCenter, const float Radius, const FLinearColor& Color, const float Thickness)
    {
        FVector2D Previous(CircleCenter.X + Radius, CircleCenter.Y);
        for (int32 Segment = 1; Segment <= 40; ++Segment)
        {
            const float Angle = 2.0f * PI * Segment / 40.0f;
            const FVector2D Current(CircleCenter.X + FMath::Cos(Angle) * Radius,
                CircleCenter.Y + FMath::Sin(Angle) * Radius);
            DrawLine(Previous.X, Previous.Y, Current.X, Current.Y, Color, Thickness);
            Previous = Current;
        }
    };

    DrawCircle(Center, HalfSize * 0.33f, FLinearColor(0.0f, 0.20f, 0.27f, 0.75f), 1.0f);
    DrawCircle(Center, HalfSize * 0.66f, FLinearColor(0.0f, 0.20f, 0.27f, 0.75f), 1.0f);
    DrawCircle(Center, HalfSize, FLinearColor(0.0f, 0.38f, 0.48f, 0.9f), 1.5f);
    DrawLine(Center.X - HalfSize, Center.Y, Center.X + HalfSize, Center.Y,
        FLinearColor(0.0f, 0.18f, 0.24f, 0.7f), 1.0f);
    DrawLine(Center.X, Center.Y - HalfSize, Center.X, Center.Y + HalfSize,
        FLinearColor(0.0f, 0.18f, 0.24f, 0.7f), 1.0f);

    DrawText(TEXT("N"), FLinearColor(0.9f, 0.76f, 0.18f), Center.X - 3.0f, ContentY + 1.0f, SmallFont, 0.56f);
    DrawText(TEXT("E"), FLinearColor(0.55f, 0.75f, 0.82f), ContentX + ContentSize - 10.0f, Center.Y - 5.0f, SmallFont, 0.50f);
    DrawText(TEXT("S"), FLinearColor(0.55f, 0.75f, 0.82f), Center.X - 3.0f, ContentY + ContentSize - 11.0f, SmallFont, 0.50f);
    DrawText(TEXT("W"), FLinearColor(0.55f, 0.75f, 0.82f), ContentX + 2.0f, Center.Y - 5.0f, SmallFont, 0.50f);

    const FVector Origin = ActiveRobot->GetActorLocation();
    const auto WorldToLocalMap = [Origin, Center, HalfSize, WorldRadius](const FVector& WorldLocation, bool& bOutAtEdge)
    {
        FVector2D Delta(WorldLocation.X - Origin.X, WorldLocation.Y - Origin.Y);
        bOutAtEdge = Delta.Size() > WorldRadius;
        Delta = Delta.GetClampedToMaxSize(WorldRadius);
        return Center + FVector2D(Delta.X / WorldRadius * HalfSize, -Delta.Y / WorldRadius * HalfSize);
    };

    for (TActorIterator<APowerRelay> It(GetWorld()); It; ++It)
    {
        bool bAtEdge = false;
        const FVector2D Marker = WorldToLocalMap(It->GetActorLocation(), bAtEdge);
        const bool bFriendlyRelay = It->GetTeamId() == ActiveRobot->GetTeamId();
        const FLinearColor Color = bFriendlyRelay
            ? (It->IsRelayPowered() ? FLinearColor(0.0f, 0.85f, 1.0f) : FLinearColor(1.0f, 0.55f, 0.04f))
            : (It->IsRelayPowered() ? FLinearColor(1.0f, 0.04f, 0.14f) : FLinearColor(0.5f, 0.0f, 0.04f));
        DrawLine(Marker.X - 4.0f, Marker.Y, Marker.X + 4.0f, Marker.Y, Color, bAtEdge ? 1.0f : 2.0f);
        DrawLine(Marker.X, Marker.Y - 4.0f, Marker.X, Marker.Y + 4.0f, Color, bAtEdge ? 1.0f : 2.0f);
    }
    for (TActorIterator<APowerGenerator> It(GetWorld()); It; ++It)
    {
        bool bAtEdge = false;
        const FVector2D Marker = WorldToLocalMap(It->GetActorLocation(), bAtEdge);
        const bool bFriendlyGenerator = It->GetPowerComponent()->GetGridId() == ActiveRobot->GetTeamGridId();
        DrawRect(bFriendlyGenerator ? FLinearColor(0.95f, 0.72f, 0.12f) : FLinearColor(1.0f, 0.02f, 0.14f),
            Marker.X - 4.0f, Marker.Y - 4.0f, 8.0f, 8.0f);
    }
    for (TActorIterator<AFieldRobot> It(GetWorld()); It; ++It)
    {
        if (*It == ActiveRobot) continue;
        bool bAtEdge = false;
        const FVector2D Marker = WorldToLocalMap(It->GetActorLocation(), bAtEdge);
        const bool bFriendlyRobot = It->GetTeamId() == ActiveRobot->GetTeamId();
        const FLinearColor RobotColor = bFriendlyRobot
            ? (It->IsOperational() ? FLinearColor(0.2f, 1.0f, 0.72f) : FLinearColor(0.45f, 0.45f, 0.45f))
            : (It->IsOperational() ? FLinearColor(1.0f, 0.02f, 0.14f) : FLinearColor(0.35f, 0.08f, 0.1f));
        if (bFriendlyRobot)
        {
            DrawRect(RobotColor, Marker.X - 3.0f, Marker.Y - 3.0f, 6.0f, 6.0f);
        }
        else
        {
            const float Size = bAtEdge ? 4.0f : 6.0f;
            DrawLine(Marker.X, Marker.Y - Size, Marker.X + Size, Marker.Y, RobotColor, 2.0f);
            DrawLine(Marker.X + Size, Marker.Y, Marker.X, Marker.Y + Size, RobotColor, 2.0f);
            DrawLine(Marker.X, Marker.Y + Size, Marker.X - Size, Marker.Y, RobotColor, 2.0f);
            DrawLine(Marker.X - Size, Marker.Y, Marker.X, Marker.Y - Size, RobotColor, 2.0f);
        }
    }
    for (TActorIterator<AFieldMissile> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() == ActiveRobot->GetTeamId()) continue;
        bool bAtEdge = false;
        const FVector2D Marker = WorldToLocalMap(It->GetActorLocation(), bAtEdge);
        FVector2D Direction(It->GetVelocity().X, -It->GetVelocity().Y);
        Direction.Normalize();
        const FVector2D Side(-Direction.Y, Direction.X);
        const float Size = bAtEdge ? 3.5f : 6.0f;
        const FLinearColor MissileColor(1.0f, 0.04f, 0.1f);
        const FVector2D Tip = Marker + Direction * Size;
        const FVector2D Left = Marker - Direction * Size * 0.7f + Side * Size * 0.65f;
        const FVector2D Right = Marker - Direction * Size * 0.7f - Side * Size * 0.65f;
        DrawLine(Tip.X, Tip.Y, Left.X, Left.Y, MissileColor, 2.0f);
        DrawLine(Left.X, Left.Y, Right.X, Right.Y, MissileColor, 2.0f);
        DrawLine(Right.X, Right.Y, Tip.X, Tip.Y, MissileColor, 2.0f);
    }
    for (TActorIterator<AEnemyTurret> It(GetWorld()); It; ++It)
    {
        bool bAtEdge = false;
        const FVector2D Marker = WorldToLocalMap(It->GetActorLocation(), bAtEdge);
        const float Size = bAtEdge ? 4.0f : 6.0f;
        DrawRect(FLinearColor(1.0f, 0.05f, 0.12f), Marker.X - Size * 0.5f, Marker.Y - Size * 0.5f, Size, Size);
    }
    for (TActorIterator<AEnemyCommandCore> It(GetWorld()); It; ++It)
    {
        bool bAtEdge = false;
        const FVector2D Marker = WorldToLocalMap(It->GetActorLocation(), bAtEdge);
        DrawLine(Marker.X, Marker.Y - 7.0f, Marker.X + 7.0f, Marker.Y, FLinearColor(1.0f, 0.0f, 0.18f), 2.0f);
        DrawLine(Marker.X + 7.0f, Marker.Y, Marker.X, Marker.Y + 7.0f, FLinearColor(1.0f, 0.0f, 0.18f), 2.0f);
        DrawLine(Marker.X, Marker.Y + 7.0f, Marker.X - 7.0f, Marker.Y, FLinearColor(1.0f, 0.0f, 0.18f), 2.0f);
        DrawLine(Marker.X - 7.0f, Marker.Y, Marker.X, Marker.Y - 7.0f, FLinearColor(1.0f, 0.0f, 0.18f), 2.0f);
    }

    if (ActiveRobot->GetCurrentOrder() == EFieldRobotOrder::GoToPosition
        || ActiveRobot->GetCurrentOrder() == EFieldRobotOrder::Sentry
        || ActiveRobot->GetCurrentOrder() == EFieldRobotOrder::Patrol)
    {
        bool bAtEdge = false;
        const FVector2D Destination = WorldToLocalMap(ActiveRobot->GetOrderDestination(), bAtEdge);
        DrawLine(Destination.X - 5.0f, Destination.Y, Destination.X + 5.0f, Destination.Y,
            FLinearColor(1.0f, 0.78f, 0.12f), 2.0f);
        DrawLine(Destination.X, Destination.Y - 5.0f, Destination.X, Destination.Y + 5.0f,
            FLinearColor(1.0f, 0.78f, 0.12f), 2.0f);
    }

    const float YawRadians = FMath::DegreesToRadians(ActiveRobot->GetActorRotation().Yaw);
    const FVector2D Forward(FMath::Cos(YawRadians), -FMath::Sin(YawRadians));
    const FVector2D Side(-Forward.Y, Forward.X);
    const FVector2D Tip = Center + Forward * 11.0f;
    const FVector2D Left = Center - Forward * 7.0f + Side * 6.0f;
    const FVector2D Right = Center - Forward * 7.0f - Side * 6.0f;
    DrawLine(Tip.X, Tip.Y, Left.X, Left.Y, FLinearColor(0.2f, 1.0f, 0.72f), 2.5f);
    DrawLine(Left.X, Left.Y, Right.X, Right.Y, FLinearColor(0.2f, 1.0f, 0.72f), 2.5f);
    DrawLine(Right.X, Right.Y, Tip.X, Tip.Y, FLinearColor(0.2f, 1.0f, 0.72f), 2.5f);

    DrawText(FString::Printf(TEXT("RANGE %3.0f M  //  GRID %s"), WorldRadius / 100.0f,
        ActiveRobot->HasGridCoverage() ? TEXT("LINK") : TEXT("OFF")),
        FLinearColor(0.58f, 0.76f, 0.82f), MapX + 8.0f, MapY + MapSize + 3.0f, SmallFont, 0.52f);
}

void APrototypeHUD::DrawNavigationRose(const AFieldRobot* ActiveRobot, const float ViewportWidth,
    UFont* SmallFont, UFont* MediumFont)
{
    if (!ActiveRobot) return;
    const float RoseWidth = FMath::Clamp(ViewportWidth * 0.27f, 280.0f, 340.0f);
    const float RoseX = ViewportWidth * 0.5f - RoseWidth * 0.5f;
    const float RoseY = 20.0f;
    const float CenterX = RoseX + RoseWidth * 0.5f;
    const float Heading = FMath::Fmod(90.0f - ActiveRobot->GetActorRotation().Yaw + 360.0f, 360.0f);

    DrawRect(FLinearColor(0.003f, 0.014f, 0.024f, 0.88f), RoseX, RoseY, RoseWidth, 44.0f);
    DrawLine(RoseX + 10.0f, RoseY + 31.0f, RoseX + RoseWidth - 10.0f, RoseY + 31.0f,
        FLinearColor(0.0f, 0.36f, 0.48f, 0.9f), 1.0f);

    const TCHAR* Labels[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW") };
    for (int32 Bearing = 0; Bearing < 360; Bearing += 15)
    {
        const float Delta = FMath::FindDeltaAngleDegrees(Heading, static_cast<float>(Bearing));
        if (FMath::Abs(Delta) > 62.0f) continue;
        const float X = CenterX + Delta / 62.0f * (RoseWidth * 0.44f);
        const bool bMajor = Bearing % 45 == 0;
        const float TickTop = bMajor ? RoseY + 18.0f : RoseY + 24.0f;
        DrawLine(X, TickTop, X, RoseY + 31.0f,
            bMajor ? FLinearColor(0.2f, 0.9f, 1.0f) : FLinearColor(0.2f, 0.48f, 0.56f), bMajor ? 2.0f : 1.0f);
        if (bMajor)
        {
            DrawText(Labels[Bearing / 45], Bearing == 0 ? FLinearColor(1.0f, 0.78f, 0.12f) : FLinearColor::White,
                X - (Bearing % 90 == 0 ? 3.0f : 6.0f), RoseY + 3.0f, MediumFont, 0.56f);
        }
    }

    DrawLine(CenterX, RoseY + 29.0f, CenterX, RoseY + 41.0f, FLinearColor(1.0f, 0.62f, 0.05f), 3.0f);
    DrawLine(CenterX - 4.0f, RoseY + 37.0f, CenterX, RoseY + 41.0f, FLinearColor(1.0f, 0.62f, 0.05f), 2.0f);
    DrawLine(CenterX + 4.0f, RoseY + 37.0f, CenterX, RoseY + 41.0f, FLinearColor(1.0f, 0.62f, 0.05f), 2.0f);
    DrawText(FString::Printf(TEXT("%03.0f DEG"), Heading), FLinearColor(0.9f, 0.94f, 0.96f),
        RoseX + RoseWidth - 57.0f, RoseY + 32.0f, SmallFont, 0.50f);
}

void APrototypeHUD::DrawRadarTargets(const AFieldRobot* ActiveRobot, const float ViewportWidth,
    const float ViewportHeight, UFont* SmallFont)
{
    if (!ActiveRobot || !PlayerOwner || !GetWorld()) return;

    const float RadarRange = 50000.0f * FMath::Clamp(ActiveRobot->GetSensorIntegrity(), 0.25f, 1.0f);
    const float RadarRangeSquared = FMath::Square(RadarRange);
    const AActor* LockTarget = ActiveRobot->GetMissileLockTarget();
    const float LockProgress = ActiveRobot->GetMissileLockProgress();

    const auto DrawDetectedTarget = [&](AActor* Target, const FString& TargetLabel)
    {
        if (!IsValid(Target)) return;
        const float DistanceSquared = FVector::DistSquared2D(ActiveRobot->GetActorLocation(), Target->GetActorLocation());
        if (DistanceSquared > RadarRangeSquared) return;

        FVector Center;
        FVector Extent;
        Target->GetActorBounds(true, Center, Extent);
        Extent.X = FMath::Max(Extent.X, 45.0f);
        Extent.Y = FMath::Max(Extent.Y, 45.0f);
        Extent.Z = FMath::Max(Extent.Z, 55.0f);

        float MinX = ViewportWidth;
        float MinY = ViewportHeight;
        float MaxX = 0.0f;
        float MaxY = 0.0f;
        int32 ProjectedCorners = 0;
        for (int32 XSign = -1; XSign <= 1; XSign += 2)
        {
            for (int32 YSign = -1; YSign <= 1; YSign += 2)
            {
                for (int32 ZSign = -1; ZSign <= 1; ZSign += 2)
                {
                    FVector2D Screen;
                    const FVector Corner = Center + FVector(Extent.X * XSign, Extent.Y * YSign, Extent.Z * ZSign);
                    if (!PlayerOwner->ProjectWorldLocationToScreen(Corner, Screen, true)) continue;
                    MinX = FMath::Min(MinX, Screen.X);
                    MinY = FMath::Min(MinY, Screen.Y);
                    MaxX = FMath::Max(MaxX, Screen.X);
                    MaxY = FMath::Max(MaxY, Screen.Y);
                    ++ProjectedCorners;
                }
            }
        }
        if (ProjectedCorners < 2 || MaxX < 16.0f || MinX > ViewportWidth - 16.0f
            || MaxY < 16.0f || MinY > ViewportHeight - 16.0f)
        {
            return;
        }

        MinX = FMath::Clamp(MinX - 6.0f, 18.0f, ViewportWidth - 18.0f);
        MaxX = FMath::Clamp(MaxX + 6.0f, 18.0f, ViewportWidth - 18.0f);
        MinY = FMath::Clamp(MinY - 6.0f, 18.0f, ViewportHeight - 18.0f);
        MaxY = FMath::Clamp(MaxY + 6.0f, 18.0f, ViewportHeight - 18.0f);
        if (MaxX - MinX < 24.0f) { MinX -= 12.0f; MaxX += 12.0f; }
        if (MaxY - MinY < 24.0f) { MinY -= 12.0f; MaxY += 12.0f; }

        const bool bLockCandidate = Target == LockTarget;
        const bool bLocked = bLockCandidate && ActiveRobot->HasMissileLock();
        const FLinearColor Color = bLocked ? FLinearColor(1.0f, 0.03f, 0.02f)
            : (bLockCandidate ? FLinearColor(1.0f, 0.68f, 0.04f) : FLinearColor(1.0f, 0.16f, 0.08f, 0.92f));
        const float Thickness = bLockCandidate ? 2.5f : 1.5f;
        const float CornerLength = FMath::Clamp(FMath::Min(MaxX - MinX, MaxY - MinY) * 0.28f, 8.0f, 22.0f);

        DrawLine(MinX, MinY, MinX + CornerLength, MinY, Color, Thickness);
        DrawLine(MinX, MinY, MinX, MinY + CornerLength, Color, Thickness);
        DrawLine(MaxX, MinY, MaxX - CornerLength, MinY, Color, Thickness);
        DrawLine(MaxX, MinY, MaxX, MinY + CornerLength, Color, Thickness);
        DrawLine(MinX, MaxY, MinX + CornerLength, MaxY, Color, Thickness);
        DrawLine(MinX, MaxY, MinX, MaxY - CornerLength, Color, Thickness);
        DrawLine(MaxX, MaxY, MaxX - CornerLength, MaxY, Color, Thickness);
        DrawLine(MaxX, MaxY, MaxX, MaxY - CornerLength, Color, Thickness);

        const float DistanceMeters = FMath::Sqrt(DistanceSquared) / 100.0f;
        const FString State = bLocked ? TEXT("LOCK") : (bLockCandidate
            ? FString::Printf(TEXT("ACQ %02.0f%%"), LockProgress * 100.0f) : TEXT("RADAR"));
        DrawText(FString::Printf(TEXT("%s // %s // %.0f M"), *State, *TargetLabel, DistanceMeters),
            Color, MinX, FMath::Max(18.0f, MinY - 15.0f), SmallFont, bLockCandidate ? 0.62f : 0.54f);
    };

    for (TActorIterator<AFieldRobot> It(GetWorld()); It; ++It)
    {
        if (*It != ActiveRobot && It->GetTeamId() != ActiveRobot->GetTeamId() && It->IsOperational())
            DrawDetectedTarget(*It, It->GetRoleDisplayName().ToString());
    }
    for (TActorIterator<AEnemyTurret> It(GetWorld()); It; ++It)
        DrawDetectedTarget(*It, TEXT("TURRET"));
    for (TActorIterator<AEnemyCommandCore> It(GetWorld()); It; ++It)
        DrawDetectedTarget(*It, TEXT("COMMAND CORE"));
    for (TActorIterator<APowerRelay> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() != ActiveRobot->GetTeamId())
            DrawDetectedTarget(*It, TEXT("POWER NODE"));
    }
}

void APrototypeHUD::DrawDamageModel(const AFieldRobot* ActiveRobot, const float ViewportWidth,
    const float ViewportHeight, UFont* SmallFont, UFont* MediumFont)
{
    if (!ActiveRobot) return;

    const float PanelX = ViewportWidth - 252.0f;
    const float PanelY = 104.0f;
    const float Flash = ActiveRobot->GetDamageFlashRatio();
    const EFieldRobotSubsystem LastHit = ActiveRobot->GetLastDamagedSubsystem();
    const auto IntegrityColor = [Flash, LastHit](const float Ratio, const EFieldRobotSubsystem Subsystem)
    {
        FLinearColor Color = Ratio > 0.7f ? FLinearColor(0.1f, 0.9f, 0.62f)
            : (Ratio > 0.4f ? FLinearColor(1.0f, 0.65f, 0.05f) : FLinearColor(1.0f, 0.06f, 0.08f));
        if (Subsystem == LastHit && Flash > 0.0f)
            Color = Color + FLinearColor(1.0f, 0.8f, 0.6f) * Flash;
        return Color;
    };

    DrawRect(FLinearColor(0.005f, 0.015f, 0.025f, 0.95f), PanelX, PanelY, 230.0f, 166.0f);
    DrawText(TEXT("LIVE DAMAGE MODEL"), FLinearColor(0.0f, 0.86f, 1.0f),
        PanelX + 12.0f, PanelY + 9.0f, MediumFont, 0.60f);

    const struct FReadout { const TCHAR* Label; float Ratio; EFieldRobotSubsystem Subsystem; } Readouts[] = {
        { TEXT("HULL"), ActiveRobot->GetHealthRatio(), EFieldRobotSubsystem::None },
        { TEXT("HELM"), ActiveRobot->GetHelmIntegrity(), EFieldRobotSubsystem::Helm },
        { TEXT("SENS"), ActiveRobot->GetSensorIntegrity(), EFieldRobotSubsystem::Sensors },
        { TEXT("WEAP"), ActiveRobot->GetWeaponsIntegrity(), EFieldRobotSubsystem::Weapons },
        { TEXT("COMM"), ActiveRobot->GetCommunicationsIntegrity(), EFieldRobotSubsystem::Communications },
        { TEXT("TARG"), ActiveRobot->GetTargetingIntegrity(), EFieldRobotSubsystem::Targeting }
    };
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Readouts); ++Index)
    {
        const float Y = PanelY + 35.0f + Index * 16.0f;
        DrawText(FString::Printf(TEXT("%s .... %3.0f%%"), Readouts[Index].Label, Readouts[Index].Ratio * 100.0f),
            IntegrityColor(Readouts[Index].Ratio, Readouts[Index].Subsystem),
            PanelX + 12.0f, Y, SmallFont, 0.54f);
    }

    const float ModelX = PanelX + 164.0f;
    const float ModelY = PanelY + 38.0f;
    const FLinearColor HullColor = IntegrityColor(ActiveRobot->GetHealthRatio(), EFieldRobotSubsystem::None)
        + FLinearColor(0.7f, 0.08f, 0.04f) * Flash * 0.35f;
    const FLinearColor HelmColor = IntegrityColor(ActiveRobot->GetHelmIntegrity(), EFieldRobotSubsystem::Helm);
    const FLinearColor SensorColor = IntegrityColor(ActiveRobot->GetSensorIntegrity(), EFieldRobotSubsystem::Sensors);
    const FLinearColor WeaponColor = IntegrityColor(ActiveRobot->GetWeaponsIntegrity(), EFieldRobotSubsystem::Weapons);
    const FLinearColor CommsColor = IntegrityColor(ActiveRobot->GetCommunicationsIntegrity(), EFieldRobotSubsystem::Communications);
    const FLinearColor TargetColor = IntegrityColor(ActiveRobot->GetTargetingIntegrity(), EFieldRobotSubsystem::Targeting);

    DrawLine(ModelX + 28.0f, ModelY + 1.0f, ModelX + 28.0f, ModelY + 11.0f, CommsColor, 2.0f);
    DrawLine(ModelX + 23.0f, ModelY + 1.0f, ModelX + 33.0f, ModelY + 1.0f, CommsColor, 2.0f);
    DrawRect(SensorColor, ModelX + 19.0f, ModelY + 12.0f, 18.0f, 13.0f);
    DrawLine(ModelX + 22.0f, ModelY + 18.0f, ModelX + 34.0f, ModelY + 18.0f, TargetColor, 2.0f);
    DrawLine(ModelX + 28.0f, ModelY + 14.0f, ModelX + 28.0f, ModelY + 23.0f, TargetColor, 2.0f);
    DrawRect(HullColor, ModelX + 15.0f, ModelY + 29.0f, 26.0f, 33.0f);
    DrawRect(WeaponColor, ModelX + 1.0f, ModelY + 34.0f, 11.0f, 21.0f);
    DrawRect(WeaponColor, ModelX + 44.0f, ModelY + 34.0f, 11.0f, 21.0f);
    DrawLine(ModelX + 12.0f, ModelY + 40.0f, ModelX + 15.0f, ModelY + 40.0f, WeaponColor, 3.0f);
    DrawLine(ModelX + 41.0f, ModelY + 40.0f, ModelX + 44.0f, ModelY + 40.0f, WeaponColor, 3.0f);
    DrawRect(HelmColor, ModelX + 17.0f, ModelY + 66.0f, 9.0f, 27.0f);
    DrawRect(HelmColor, ModelX + 31.0f, ModelY + 66.0f, 9.0f, 27.0f);

    const TCHAR* LastHitLabel = TEXT("NONE");
    switch (LastHit)
    {
    case EFieldRobotSubsystem::Helm: LastHitLabel = TEXT("HELM"); break;
    case EFieldRobotSubsystem::Sensors: LastHitLabel = TEXT("SENSORS"); break;
    case EFieldRobotSubsystem::Weapons: LastHitLabel = TEXT("WEAPONS"); break;
    case EFieldRobotSubsystem::Communications: LastHitLabel = TEXT("COMMS"); break;
    case EFieldRobotSubsystem::Targeting: LastHitLabel = TEXT("TARGETING"); break;
    default: break;
    }
    const FString FooterText = ActiveRobot->IsInRepairBay()
        ? TEXT("BASE SERVICE // REPAIRING")
        : FString::Printf(TEXT("LAST HIT // %s"), LastHitLabel);
    DrawText(FooterText,
        ActiveRobot->IsInRepairBay() ? FLinearColor(0.2f, 1.0f, 0.55f) : FLinearColor(0.7f, 0.8f, 0.84f),
        PanelX + 12.0f, PanelY + 145.0f, SmallFont, 0.54f);

    if (Flash > 0.0f)
    {
        const FLinearColor WarningColor(1.0f, 0.01f, 0.02f, Flash * 0.7f);
        const float Border = 10.0f + Flash * 9.0f;
        DrawRect(WarningColor, 0.0f, 0.0f, ViewportWidth, Border);
        DrawRect(WarningColor, 0.0f, ViewportHeight - Border, ViewportWidth, Border);
        DrawRect(WarningColor, 0.0f, 0.0f, Border, ViewportHeight);
        DrawRect(WarningColor, ViewportWidth - Border, 0.0f, Border, ViewportHeight);
        DrawText(FString::Printf(TEXT("HULL IMPACT // %s // -%.0f"), LastHitLabel,
                ActiveRobot->GetLastDamageAmount()),
            FLinearColor(1.0f, 0.2f + Flash * 0.5f, 0.15f), ViewportWidth * 0.5f - 92.0f,
            92.0f, MediumFont, 0.64f);
    }
}

void APrototypeHUD::DrawMissileAlert(const AFieldRobot* ActiveRobot, const float ViewportWidth,
    UFont* SmallFont, UFont* MediumFont)
{
    if (!ActiveRobot || !GetWorld()) return;

    const AFieldMissile* PrimaryThreat = nullptr;
    bool bPrimaryTargetsActiveRobot = false;
    int32 ThreatCount = 0;
    float BestThreatScore = TNumericLimits<float>::Max();
    float PrimaryDistance = 0.0f;
    float PrimaryETA = 0.0f;

    for (TActorIterator<AFieldMissile> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() == ActiveRobot->GetTeamId()) continue;
        const AFieldRobot* TargetRobot = Cast<AFieldRobot>(It->GetHomingTargetActor());
        const bool bTargetsFriendly = TargetRobot && TargetRobot->GetTeamId() == ActiveRobot->GetTeamId();
        const bool bTargetsActive = TargetRobot == ActiveRobot;
        const float DistanceToActive = FVector::Dist(It->GetActorLocation(), ActiveRobot->GetActorLocation());
        if (!bTargetsFriendly && DistanceToActive > 30000.0f) continue;

        ++ThreatCount;
        const float ThreatDistance = bTargetsFriendly
            ? FVector::Dist(It->GetActorLocation(), TargetRobot->GetActorLocation()) : DistanceToActive;
        const float ETA = ThreatDistance / FMath::Max(1.0f, It->GetMissileSpeed());
        const float Priority = bTargetsActive ? 0.0f : (bTargetsFriendly ? 1000.0f : 2000.0f);
        const float Score = Priority + ETA;
        if (Score < BestThreatScore)
        {
            BestThreatScore = Score;
            PrimaryThreat = *It;
            bPrimaryTargetsActiveRobot = bTargetsActive;
            PrimaryDistance = ThreatDistance;
            PrimaryETA = ETA;
        }
    }
    if (!PrimaryThreat) return;

    const FVector ToMissile = (PrimaryThreat->GetActorLocation() - ActiveRobot->GetActorLocation()).GetSafeNormal2D();
    const float ForwardDot = FVector::DotProduct(ActiveRobot->GetActorForwardVector(), ToMissile);
    const float RightDot = FVector::DotProduct(ActiveRobot->GetActorRightVector(), ToMissile);
    const TCHAR* DirectionLabel = FMath::Abs(RightDot) > FMath::Abs(ForwardDot)
        ? (RightDot >= 0.0f ? TEXT("STARBOARD") : TEXT("PORT"))
        : (ForwardDot >= 0.0f ? TEXT("AHEAD") : TEXT("REAR"));

    const float Pulse = 0.58f + FMath::Sin(GetWorld()->GetTimeSeconds() * 11.0f) * 0.22f;
    const FLinearColor AlertColor(1.0f, 0.03f + Pulse * 0.12f, 0.04f, 1.0f);
    const float PanelWidth = 310.0f;
    const float PanelX = ViewportWidth * 0.5f - PanelWidth * 0.5f;
    const float PanelY = ActiveRobot->GetDamageFlashRatio() > 0.0f ? 124.0f : 76.0f;
    DrawRect(FLinearColor(0.16f, 0.0f, 0.01f, 0.92f), PanelX, PanelY, PanelWidth, 42.0f);
    DrawLine(PanelX, PanelY, PanelX + PanelWidth, PanelY, AlertColor, 3.0f + Pulse * 2.0f);
    DrawText(bPrimaryTargetsActiveRobot ? TEXT("MISSILE ALERT // YOU ARE TARGETED")
            : TEXT("SQUAD ALERT // HOSTILE MISSILE"),
        AlertColor, PanelX + 38.0f, PanelY + 5.0f, MediumFont, 0.60f);
    DrawText(FString::Printf(TEXT("%s  //  %d INBOUND  //  %3.0f M  //  ETA %.1f"),
            DirectionLabel, ThreatCount, PrimaryDistance / 100.0f, PrimaryETA),
        FLinearColor(1.0f, 0.78f, 0.3f), PanelX + 28.0f, PanelY + 24.0f, SmallFont, 0.54f);
}

void APrototypeHUD::DrawBar(const float X, const float Y, const float Width, const float Height,
    const float Ratio, const FLinearColor& Color, const FString& Label)
{
    DrawText(Label, FLinearColor(0.6f, 0.72f, 0.78f), X, Y - 13.0f, GEngine->GetSmallFont(), 0.60f);
    DrawRect(FLinearColor(0.02f, 0.04f, 0.055f, 1.0f), X, Y, Width, Height);
    DrawRect(Color, X + 2.0f, Y + 2.0f, (Width - 4.0f) * FMath::Clamp(Ratio, 0.0f, 1.0f), Height - 4.0f);
}
