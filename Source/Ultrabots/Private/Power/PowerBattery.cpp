#include "Power/PowerBattery.h"
#include "Components/StaticMeshComponent.h"
#include "Power/PowerComponent.h"

APowerBattery::APowerBattery()
{
    BatteryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BatteryMesh"));
    BatteryMesh->SetupAttachment(RootComponent);
    Power = CreateDefaultSubobject<UPowerComponent>(TEXT("Power"));
    Power->SetPowerRole(EPowerRole::Storage);
}
