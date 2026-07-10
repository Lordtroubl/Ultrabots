#include "Power/PowerConnector.h"
#include "Components/StaticMeshComponent.h"
#include "Power/PowerComponent.h"

APowerConnector::APowerConnector()
{
    ConnectorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ConnectorMesh"));
    ConnectorMesh->SetupAttachment(RootComponent);
    Power = CreateDefaultSubobject<UPowerComponent>(TEXT("Power"));
    Power->SetPowerRole(EPowerRole::Connector);
}

void APowerConnector::AssignComponentToNetwork(UPowerComponent* TargetComponent)
{
    if (IsValid(TargetComponent)) TargetComponent->SetGridId(Power->GetGridId());
}
