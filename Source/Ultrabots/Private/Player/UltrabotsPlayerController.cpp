#include "Player/UltrabotsPlayerController.h"

#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "Core/UltrabotsGameMode.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Player/CommandCameraPawn.h"
#include "Power/PowerRelay.h"
#include "Robots/FieldRobot.h"
#include "SaveSystem/UltrabotsSaveGame.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

const FString AUltrabotsPlayerController::CampaignSlotName = TEXT("UltrabotsCampaign");

AUltrabotsPlayerController::AUltrabotsPlayerController()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AUltrabotsPlayerController::BeginPlay()
{
    Super::BeginPlay();
    bShowMouseCursor = false;
    SetInputMode(FInputModeGameOnly());
    GetWorldTimerManager().SetTimer(InitializeTimer, this, &AUltrabotsPlayerController::InitializeSquad, 0.2f, true, 0.1f);
}

void AUltrabotsPlayerController::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bFrontEndMenuOpen || bPauseMenuOpen) return;
    if (AFieldRobot* Robot = Cast<AFieldRobot>(GetPawn()))
    {
        if (!Robot->IsOperational())
        {
            CycleRobot();
        }
    }
}

void AUltrabotsPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindAction(TEXT("SelectRobot1"), IE_Pressed, this, &AUltrabotsPlayerController::SelectRobot1);
    InputComponent->BindAction(TEXT("SelectRobot2"), IE_Pressed, this, &AUltrabotsPlayerController::SelectRobot2);
    InputComponent->BindAction(TEXT("SelectRobot3"), IE_Pressed, this, &AUltrabotsPlayerController::SelectRobot3);
    InputComponent->BindAction(TEXT("CycleRobot"), IE_Pressed, this, &AUltrabotsPlayerController::CycleRobot);
    InputComponent->BindAction(TEXT("TacticalView"), IE_Pressed, this, &AUltrabotsPlayerController::ToggleTacticalView);
    InputComponent->BindAction(TEXT("PossessSelected"), IE_Pressed, this, &AUltrabotsPlayerController::PossessSelectedRobot);
    InputComponent->BindAction(TEXT("CommandGoTo"), IE_Pressed, this, &AUltrabotsPlayerController::CommandGoTo);
    InputComponent->BindAction(TEXT("CommandHold"), IE_Pressed, this, &AUltrabotsPlayerController::CommandHold);
    InputComponent->BindAction(TEXT("CommandSentry"), IE_Pressed, this, &AUltrabotsPlayerController::CommandSentry);
    InputComponent->BindAction(TEXT("CommandPatrol"), IE_Pressed, this, &AUltrabotsPlayerController::CommandPatrol);
    InputComponent->BindAction(TEXT("CommandEngage"), IE_Pressed, this, &AUltrabotsPlayerController::CommandEngage);
    InputComponent->BindAction(TEXT("CommandReturn"), IE_Pressed, this, &AUltrabotsPlayerController::CommandReturnToBase);
    InputComponent->BindAction(TEXT("PowerNet"), IE_Pressed, this, &AUltrabotsPlayerController::PowerPriorityNet);
    InputComponent->BindAction(TEXT("PowerRepair"), IE_Pressed, this, &AUltrabotsPlayerController::PowerPriorityRepair);
    InputComponent->BindAction(TEXT("PowerConstruction"), IE_Pressed, this, &AUltrabotsPlayerController::PowerPriorityConstruction);

    InputComponent->BindAction(TEXT("PauseMenu"), IE_Pressed, this, &AUltrabotsPlayerController::TogglePauseMenu).bExecuteWhenPaused = true;
    InputComponent->BindAction(TEXT("QuickSave"), IE_Pressed, this, &AUltrabotsPlayerController::SaveCampaign).bExecuteWhenPaused = true;
    InputComponent->BindAction(TEXT("MenuClick"), IE_Pressed, this, &AUltrabotsPlayerController::HandleMenuClick).bExecuteWhenPaused = true;
    InputComponent->BindAction(TEXT("MenuNew"), IE_Pressed, this, &AUltrabotsPlayerController::StartNewGame).bExecuteWhenPaused = true;
    InputComponent->BindAction(TEXT("MenuLoad"), IE_Pressed, this, &AUltrabotsPlayerController::LoadCampaign).bExecuteWhenPaused = true;
}

void AUltrabotsPlayerController::InitializeSquad()
{
    Squad.Reset();
    for (TActorIterator<AFieldRobot> It(GetWorld()); It; ++It)
    {
        if (It->GetTeamId() == 0) Squad.Add(*It);
    }
    Squad.Sort([](const TWeakObjectPtr<AFieldRobot>& A, const TWeakObjectPtr<AFieldRobot>& B)
    {
        return A.IsValid() && B.IsValid()
            && static_cast<uint8>(A->GetRobotRole()) < static_cast<uint8>(B->GetRobotRole());
    });

    if (!Squad.IsEmpty())
    {
        GetWorldTimerManager().ClearTimer(InitializeTimer);
        if (FParse::Param(FCommandLine::Get(), TEXT("RobotShowcase")))
        {
            const FVector CameraLocation(-135500.0f, -3600.0f, 640.0f);
            const FVector LookAtLocation(-138700.0f, 0.0f, 115.0f);
            ACameraActor* ShowcaseCamera = GetWorld()->SpawnActor<ACameraActor>(
                ACameraActor::StaticClass(), CameraLocation, (LookAtLocation - CameraLocation).Rotation());
            if (ShowcaseCamera)
            {
                ShowcaseCamera->GetCameraComponent()->SetFieldOfView(48.0f);
                SetViewTarget(ShowcaseCamera);
            }
            return;
        }
        SwitchToRobot(0);
        if (FParse::Param(FCommandLine::Get(), TEXT("StartTactical"))) ToggleTacticalView();
    }
}

void AUltrabotsPlayerController::SwitchToRobot(const int32 RobotIndex)
{
    if (!Squad.IsValidIndex(RobotIndex) || !Squad[RobotIndex].IsValid() || !Squad[RobotIndex]->IsOperational()) return;
    AFieldRobot* Robot = Squad[RobotIndex].Get();
    SelectedSquadIndex = RobotIndex;
    LastActiveRobot = Robot;
    Possess(Robot);
    bShowMouseCursor = false;
    SetInputMode(FInputModeGameOnly());
    SetControlRotation(FRotator(-8.0f, Robot->GetActorRotation().Yaw, 0.0f));
}

void AUltrabotsPlayerController::ToggleTacticalView()
{
    if (IsTacticalView())
    {
        if (USoundBase* CloseSound = LoadObject<USoundBase>(nullptr,
            TEXT("/Game/Audio/Kenney/doorClose_000.doorClose_000")))
            UGameplayStatics::PlaySound2D(this, CloseSound, 0.36f, 1.08f);
        PossessSelectedRobot();
        return;
    }

    if (AFieldRobot* Active = GetActiveRobot()) LastActiveRobot = Active;
    if (!CommandCamera.IsValid())
    {
        CommandCamera = GetWorld()->SpawnActor<ACommandCameraPawn>(ACommandCameraPawn::StaticClass(),
            FVector(0.0f, 0.0f, 220000.0f), FRotator::ZeroRotator);
    }
    if (CommandCamera.IsValid())
    {
        if (USoundBase* OpenSound = LoadObject<USoundBase>(nullptr,
            TEXT("/Game/Audio/Kenney/doorOpen_000.doorOpen_000")))
            UGameplayStatics::PlaySound2D(this, OpenSound, 0.36f, 0.96f);
        Possess(CommandCamera.Get());
        bShowMouseCursor = true;
        SetInputMode(FInputModeGameAndUI());
    }
}

AFieldRobot* AUltrabotsPlayerController::GetActiveRobot() const
{
    return Cast<AFieldRobot>(GetPawn());
}

AFieldRobot* AUltrabotsPlayerController::GetSelectedRobot() const
{
    return Squad.IsValidIndex(SelectedSquadIndex) ? Squad[SelectedSquadIndex].Get() : nullptr;
}

bool AUltrabotsPlayerController::IsTacticalView() const
{
    return Cast<ACommandCameraPawn>(GetPawn()) != nullptr;
}

bool AUltrabotsPlayerController::HasSavedGame() const
{
    return UGameplayStatics::DoesSaveGameExist(CampaignSlotName, 0);
}

void AUltrabotsPlayerController::TogglePauseMenu()
{
    if (bFrontEndMenuOpen) return;

    if (bPauseMenuOpen)
    {
        CloseMenus();
        return;
    }

    bPauseMenuOpen = true;
    RefreshSaveSummary();
    MenuStatusText = TEXT("GAME PAUSED // ESC RESUME // F9 SAVE");
    SetPause(true);
    bShowMouseCursor = true;
    SetInputMode(FInputModeGameAndUI());
}

void AUltrabotsPlayerController::HandleMenuClick()
{
    if (!bPauseMenuOpen && !bFrontEndMenuOpen) return;

    float MouseX = 0.0f;
    float MouseY = 0.0f;
    int32 ViewportWidth = 0;
    int32 ViewportHeight = 0;
    GetViewportSize(ViewportWidth, ViewportHeight);
    if (!GetMousePosition(MouseX, MouseY) || ViewportWidth <= 0 || ViewportHeight <= 0) return;

    const float ButtonW = 360.0f;
    const float ButtonH = 54.0f;
    const float ButtonX = ViewportWidth * 0.5f - ButtonW * 0.5f;
    const auto IsButtonHit = [&](const float ButtonY)
    {
        return MouseX >= ButtonX && MouseX <= ButtonX + ButtonW
            && MouseY >= ButtonY && MouseY <= ButtonY + ButtonH;
    };

    if (bPauseMenuOpen)
    {
        const float StartY = ViewportHeight * 0.38f;
        if (IsButtonHit(StartY)) CloseMenus();
        else if (IsButtonHit(StartY + 68.0f)) SaveCampaign();
        else if (IsButtonHit(StartY + 136.0f)) ReturnToMainMenu();
        else if (IsButtonHit(StartY + 204.0f)) QuitGame();
    }
    else if (bFrontEndMenuOpen)
    {
        const float StartY = ViewportHeight * 0.48f;
        if (IsButtonHit(StartY)) StartNewGame();
        else if (IsButtonHit(StartY + 68.0f)) LoadCampaign();
        else if (IsButtonHit(StartY + 136.0f)) QuitGame();
    }
}

void AUltrabotsPlayerController::StartNewGame()
{
    CloseMenus();
}

void AUltrabotsPlayerController::LoadCampaign()
{
    if (!HasSavedGame())
    {
        MenuStatusText = TEXT("NO SAVED CAMPAIGN FOUND");
        return;
    }

    UUltrabotsSaveGame* Save = Cast<UUltrabotsSaveGame>(UGameplayStatics::LoadGameFromSlot(CampaignSlotName, 0));
    if (!Save)
    {
        MenuStatusText = TEXT("SAVE LOAD FAILED");
        return;
    }

    TSet<AFieldRobot*> RestoredRobots;
    for (const FRobotSaveRecord& Record : Save->Robots)
    {
        AFieldRobot* Match = nullptr;
        for (TActorIterator<AFieldRobot> It(GetWorld()); It; ++It)
        {
            if (RestoredRobots.Contains(*It)) continue;
            if (It->GetTeamId() == Record.TeamId && static_cast<uint8>(It->GetRobotRole()) == Record.Role)
            {
                Match = *It;
                break;
            }
        }
        if (Match)
        {
            Match->RestoreSaveRecord(Record);
            RestoredRobots.Add(Match);
        }
    }

    SelectedSquadIndex = FMath::Clamp(Save->SelectedRobotIndex, 0, FMath::Max(0, Squad.Num() - 1));
    CloseMenus();
    PossessSelectedRobot();
}

void AUltrabotsPlayerController::SaveCampaign()
{
    if (bFrontEndMenuOpen) return;

    UUltrabotsSaveGame* Save = Cast<UUltrabotsSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UUltrabotsSaveGame::StaticClass()));
    if (!Save)
    {
        MenuStatusText = TEXT("SAVE FAILED");
        return;
    }

    Save->SavedAtUtc = FDateTime::UtcNow();
    Save->SelectedRobotIndex = SelectedSquadIndex;
    for (TActorIterator<AFieldRobot> It(GetWorld()); It; ++It)
    {
        FRobotSaveRecord Record;
        It->CaptureSaveRecord(Record);
        Save->Robots.Add(Record);
    }
    for (TActorIterator<APowerRelay> It(GetWorld()); It; ++It)
    {
        FRelaySaveRecord Record;
        Record.Transform = It->GetActorTransform();
        Record.GridId = It->GetGridId();
        Record.TeamId = It->GetTeamId();
        Record.bPowered = It->IsRelayPowered();
        Record.Health = It->GetCurrentHealth();
        Save->Relays.Add(Record);
    }

    const bool bSaved = UGameplayStatics::SaveGameToSlot(Save, CampaignSlotName, 0);
    RefreshSaveSummary();
    MenuStatusText = bSaved ? TEXT("CAMPAIGN SAVED") : TEXT("SAVE FAILED");
}

void AUltrabotsPlayerController::ReturnToMainMenu()
{
    SetPause(false);
    UGameplayStatics::OpenLevel(this, FName(*GetWorld()->GetName()), false);
}

void AUltrabotsPlayerController::QuitGame()
{
    UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void AUltrabotsPlayerController::OpenFrontEndMenu()
{
    bFrontEndMenuOpen = true;
    bPauseMenuOpen = false;
    RefreshSaveSummary();
    MenuStatusText = TEXT("SELECT NEW GAME OR LOAD CAMPAIGN");
    SetPause(true);
    bShowMouseCursor = true;
    SetInputMode(FInputModeGameAndUI());
}

void AUltrabotsPlayerController::CloseMenus()
{
    bFrontEndMenuOpen = false;
    bPauseMenuOpen = false;
    MenuStatusText.Empty();
    SetPause(false);
    bShowMouseCursor = IsTacticalView();
    if (IsTacticalView()) SetInputMode(FInputModeGameAndUI());
    else SetInputMode(FInputModeGameOnly());
}

void AUltrabotsPlayerController::RefreshSaveSummary()
{
    SaveSummary = TEXT("NO SAVED CAMPAIGN");
    if (UUltrabotsSaveGame* Save = Cast<UUltrabotsSaveGame>(UGameplayStatics::LoadGameFromSlot(CampaignSlotName, 0)))
    {
        SaveSummary = FString::Printf(TEXT("LAST SAVE // %s"), *Save->SavedAtUtc.ToString(TEXT("%Y-%m-%d %H:%M UTC")));
    }
}

void AUltrabotsPlayerController::SelectRobot1() { SelectSquadSlot(0); }
void AUltrabotsPlayerController::SelectRobot2() { SelectSquadSlot(1); }
void AUltrabotsPlayerController::SelectRobot3() { SelectSquadSlot(2); }

void AUltrabotsPlayerController::SelectSquadSlot(const int32 RobotIndex)
{
    if (!Squad.IsValidIndex(RobotIndex) || !Squad[RobotIndex].IsValid()) return;
    if (USoundBase* SelectSound = LoadObject<USoundBase>(nullptr,
        TEXT("/Game/Audio/Kenney/impactMetal_004.impactMetal_004")))
        UGameplayStatics::PlaySound2D(this, SelectSound, 0.22f, 1.45f);
    if (IsTacticalView()) SelectedSquadIndex = RobotIndex;
    else SwitchToRobot(RobotIndex);
}

void AUltrabotsPlayerController::PossessSelectedRobot()
{
    if (Squad.IsValidIndex(SelectedSquadIndex) && Squad[SelectedSquadIndex].IsValid()
        && Squad[SelectedSquadIndex]->IsOperational())
    {
        SwitchToRobot(SelectedSquadIndex);
    }
    else
    {
        CycleRobot();
    }
}

void AUltrabotsPlayerController::CycleRobot()
{
    if (Squad.IsEmpty()) return;
    if (IsTacticalView())
    {
        for (int32 Offset = 1; Offset <= Squad.Num(); ++Offset)
        {
            const int32 Index = (SelectedSquadIndex + Offset) % Squad.Num();
            if (Squad[Index].IsValid() && Squad[Index]->IsOperational())
            {
                SelectedSquadIndex = Index;
                return;
            }
        }
        return;
    }
    const AFieldRobot* Current = GetActiveRobot();
    int32 CurrentIndex = Squad.IndexOfByPredicate([Current](const TWeakObjectPtr<AFieldRobot>& Entry) { return Entry.Get() == Current; });
    for (int32 Offset = 1; Offset <= Squad.Num(); ++Offset)
    {
        const int32 Index = (CurrentIndex + Offset + Squad.Num()) % Squad.Num();
        if (Squad[Index].IsValid() && Squad[Index]->IsOperational())
        {
            SwitchToRobot(Index);
            return;
        }
    }
}

bool AUltrabotsPlayerController::GetCommandCursorLocation(FVector& OutLocation) const
{
    // The tactical matrix is drawn by the HUD rather than being world geometry.
    // Convert its padded map rectangle directly back into battlefield coordinates.
    float MouseX = 0.0f;
    float MouseY = 0.0f;
    int32 ViewportWidth = 0;
    int32 ViewportHeight = 0;
    GetViewportSize(ViewportWidth, ViewportHeight);
    if (GetMousePosition(MouseX, MouseY) && ViewportWidth > 0 && ViewportHeight > 0)
    {
        constexpr float MapX = 350.0f;
        constexpr float MapY = 148.0f;
        constexpr float MapPadding = 12.0f;
        constexpr float BattlefieldHalfExtent = 160934.0f;
        const float MapWidth = FMath::Max(260.0f, static_cast<float>(ViewportWidth) - 730.0f);
        const float MapHeight = static_cast<float>(ViewportHeight) - 210.0f;
        const float Left = MapX + MapPadding;
        const float Right = MapX + MapWidth - MapPadding;
        const float Top = MapY + MapPadding;
        const float Bottom = MapY + MapHeight - MapPadding;

        if (MouseX >= Left && MouseX <= Right && MouseY >= Top && MouseY <= Bottom)
        {
            OutLocation.X = FMath::GetMappedRangeValueClamped(
                FVector2D(Left, Right), FVector2D(-BattlefieldHalfExtent, BattlefieldHalfExtent), MouseX);
            OutLocation.Y = FMath::GetMappedRangeValueClamped(
                FVector2D(Bottom, Top), FVector2D(-BattlefieldHalfExtent, BattlefieldHalfExtent), MouseY);
            OutLocation.Z = 0.0f;
            return true;
        }
    }
    return false;
}

void AUltrabotsPlayerController::CommandGoTo()
{
    if (!IsTacticalView()) return;
    FVector Destination;
    if (AFieldRobot* Robot = GetSelectedRobot(); Robot && GetCommandCursorLocation(Destination))
        Robot->IssueOrder(EFieldRobotOrder::GoToPosition, Destination);
}

void AUltrabotsPlayerController::CommandHold()
{
    if (AFieldRobot* Robot = GetSelectedRobot())
        Robot->IssueOrder(EFieldRobotOrder::HoldPosition, Robot->GetActorLocation());
}

void AUltrabotsPlayerController::CommandSentry()
{
    FVector Destination;
    AFieldRobot* Robot = GetSelectedRobot();
    if (!Robot) return;
    if (!GetCommandCursorLocation(Destination)) Destination = Robot->GetActorLocation();
    Robot->IssueOrder(EFieldRobotOrder::Sentry, Destination);
}

void AUltrabotsPlayerController::CommandPatrol()
{
    FVector Destination;
    AFieldRobot* Robot = GetSelectedRobot();
    if (!Robot) return;
    if (!GetCommandCursorLocation(Destination)) Destination = Robot->GetActorLocation();
    Robot->IssueOrder(EFieldRobotOrder::Patrol, Destination);
}

void AUltrabotsPlayerController::CommandEngage()
{
    if (AFieldRobot* Robot = GetSelectedRobot())
        Robot->IssueOrder(EFieldRobotOrder::Engage, Robot->GetActorLocation());
}

void AUltrabotsPlayerController::CommandReturnToBase()
{
    if (AFieldRobot* Robot = GetSelectedRobot())
        Robot->IssueOrder(EFieldRobotOrder::ReturnToBase, Robot->GetActorLocation());
}

void AUltrabotsPlayerController::PowerPriorityNet()
{
    if (AUltrabotsGameMode* GameMode = GetWorld()->GetAuthGameMode<AUltrabotsGameMode>())
        GameMode->SetBasePowerPriority(EBasePowerPriority::Net);
}

void AUltrabotsPlayerController::PowerPriorityRepair()
{
    if (AUltrabotsGameMode* GameMode = GetWorld()->GetAuthGameMode<AUltrabotsGameMode>())
        GameMode->SetBasePowerPriority(EBasePowerPriority::Repair);
}

void AUltrabotsPlayerController::PowerPriorityConstruction()
{
    if (AUltrabotsGameMode* GameMode = GetWorld()->GetAuthGameMode<AUltrabotsGameMode>())
        GameMode->SetBasePowerPriority(EBasePowerPriority::Construction);
}
