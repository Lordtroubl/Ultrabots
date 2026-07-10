#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PrototypeHUD.generated.h"

class AFieldRobot;
class UFont;

UCLASS()
class ULTRABOTS_API APrototypeHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    void DrawBar(float X, float Y, float Width, float Height, float Ratio, const FLinearColor& Color, const FString& Label);
    void DrawCockpitMinimap(const AFieldRobot* ActiveRobot, float ViewportWidth, float ViewportHeight,
        UFont* SmallFont, UFont* MediumFont);
    void DrawNavigationRose(const AFieldRobot* ActiveRobot, float ViewportWidth,
        UFont* SmallFont, UFont* MediumFont);
    void DrawDamageModel(const AFieldRobot* ActiveRobot, float ViewportWidth, float ViewportHeight,
        UFont* SmallFont, UFont* MediumFont);
    void DrawMissileAlert(const AFieldRobot* ActiveRobot, float ViewportWidth,
        UFont* SmallFont, UFont* MediumFont);
    void DrawRadarTargets(const AFieldRobot* ActiveRobot, float ViewportWidth, float ViewportHeight,
        UFont* SmallFont);
    void DrawMenuButton(float X, float Y, float Width, float Height, const FString& Label,
        const FLinearColor& Color, UFont* Font);
    void DrawPauseMenu(float ViewportWidth, float ViewportHeight, UFont* SmallFont, UFont* MediumFont);
    void DrawFrontEndMenu(float ViewportWidth, float ViewportHeight, UFont* SmallFont, UFont* MediumFont);
};
