#include "Robots/RobotActor.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Power/PowerComponent.h"

ARobotActor::ARobotActor()
{
    PrimaryActorTick.bCanEverTick = true;

    SceneRoot = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionCapsule"));
    SceneRoot->InitCapsuleSize(48.0f, 86.0f);
    SceneRoot->SetCollisionProfileName(TEXT("Pawn"));
    SetRootComponent(SceneRoot);

    RobotMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RobotMesh"));
    RobotMesh->SetupAttachment(SceneRoot);
    RobotMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
    Power = CreateDefaultSubobject<UPowerComponent>(TEXT("Power"));
    Power->SetPowerRole(EPowerRole::Consumer);
}

void ARobotActor::AssignTask(const ERobotTaskType NewTask, AActor* NewTarget)
{
    CurrentTask = NewTask;
    TaskTarget = NewTarget;
}

void ARobotActor::ClearTask()
{
    CurrentTask = ERobotTaskType::Idle;
    TaskTarget = nullptr;
}
