#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UltrabotsPlayerController.generated.h"

class ACommandCameraPawn;
class AFieldRobot;

UCLASS()
class ULTRABOTS_API AUltrabotsPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    AUltrabotsPlayerController();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupInputComponent() override;

    UFUNCTION(BlueprintCallable, Category="Command")
    void SwitchToRobot(int32 RobotIndex);

    UFUNCTION(BlueprintCallable, Category="Command")
    void ToggleTacticalView();

    UFUNCTION(BlueprintPure, Category="Command")
    AFieldRobot* GetActiveRobot() const;

    UFUNCTION(BlueprintPure, Category="Command")
    AFieldRobot* GetSelectedRobot() const;

    UFUNCTION(BlueprintPure, Category="Command")
    int32 GetSelectedSquadIndex() const { return SelectedSquadIndex; }

    UFUNCTION(BlueprintPure, Category="Command")
    bool IsTacticalView() const;

    UFUNCTION(BlueprintPure, Category="Menu")
    bool IsFrontEndMenuOpen() const { return bFrontEndMenuOpen; }

    UFUNCTION(BlueprintPure, Category="Menu")
    bool IsPauseMenuOpen() const { return bPauseMenuOpen; }

    UFUNCTION(BlueprintPure, Category="Menu")
    bool HasSavedGame() const;

    const FString& GetSaveSummary() const { return SaveSummary; }
    const FString& GetMenuStatusText() const { return MenuStatusText; }

    const TArray<TWeakObjectPtr<AFieldRobot>>& GetSquad() const { return Squad; }

protected:
    void InitializeSquad();
    void SelectRobot1();
    void SelectRobot2();
    void SelectRobot3();
    void CycleRobot();
    void SelectSquadSlot(int32 RobotIndex);
    void PossessSelectedRobot();
    void CommandGoTo();
    void CommandHold();
    void CommandSentry();
    void CommandPatrol();
    void CommandEngage();
    void CommandReturnToBase();
    void PowerPriorityNet();
    void PowerPriorityRepair();
    void PowerPriorityConstruction();
    void TogglePauseMenu();
    void HandleMenuClick();
    void StartNewGame();
    void LoadCampaign();
    void SaveCampaign();
    void ReturnToMainMenu();
    void QuitGame();
    void OpenFrontEndMenu();
    void CloseMenus();
    void RefreshSaveSummary();
    bool GetCommandCursorLocation(FVector& OutLocation) const;

private:
    TArray<TWeakObjectPtr<AFieldRobot>> Squad;
    TWeakObjectPtr<AFieldRobot> LastActiveRobot;
    TWeakObjectPtr<ACommandCameraPawn> CommandCamera;
    FTimerHandle InitializeTimer;
    int32 SelectedSquadIndex = 0;
    bool bFrontEndMenuOpen = false;
    bool bPauseMenuOpen = false;
    FString SaveSummary = TEXT("NO SAVED CAMPAIGN");
    FString MenuStatusText;
    static const FString CampaignSlotName;
};
