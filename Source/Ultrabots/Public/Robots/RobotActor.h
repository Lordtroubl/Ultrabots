#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "RobotActor.generated.h"

class UInventoryComponent;
class UPowerComponent;
class UCapsuleComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ERobotTaskType : uint8
{
    Idle,
    Move,
    Patrol,
    Engage,
    Pursue,
    Shadow,
    Retreat,
    BuildRelay,
    Repair,
};

UCLASS(Blueprintable)
class ULTRABOTS_API ARobotActor : public APawn
{
    GENERATED_BODY()

public:
    ARobotActor();

    UFUNCTION(BlueprintPure, Category="Robot")
    UPowerComponent* GetPowerComponent() const { return Power; }

    UFUNCTION(BlueprintPure, Category="Robot")
    UInventoryComponent* GetInventoryComponent() const { return Inventory; }

    UFUNCTION(BlueprintPure, Category="Robot")
    ERobotTaskType GetCurrentTask() const { return CurrentTask; }

    UFUNCTION(BlueprintCallable, Category="Robot")
    void AssignTask(ERobotTaskType NewTask, AActor* NewTarget);

    UFUNCTION(BlueprintCallable, Category="Robot")
    void ClearTask();

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot")
    TObjectPtr<UCapsuleComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot")
    TObjectPtr<UStaticMeshComponent> RobotMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot")
    TObjectPtr<UInventoryComponent> Inventory;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power")
    TObjectPtr<UPowerComponent> Power;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Robot")
    ERobotTaskType CurrentTask = ERobotTaskType::Idle;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Robot")
    TObjectPtr<AActor> TaskTarget;
};
