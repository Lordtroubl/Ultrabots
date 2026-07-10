#include "Logistics/ConveyorActor.h"
#include "Components/SplineComponent.h"
#include "Logistics/LogisticsConnectionComponent.h"

AConveyorActor::AConveyorActor()
{
    PrimaryActorTick.bCanEverTick = true;
    Path = CreateDefaultSubobject<USplineComponent>(TEXT("Path"));
    Path->SetupAttachment(RootComponent);

    InputConnection = CreateDefaultSubobject<ULogisticsConnectionComponent>(TEXT("InputConnection"));
    InputConnection->SetupAttachment(RootComponent);
    InputConnection->ConnectionType = ELogisticsConnectionType::Input;

    OutputConnection = CreateDefaultSubobject<ULogisticsConnectionComponent>(TEXT("OutputConnection"));
    OutputConnection->SetupAttachment(RootComponent);
    OutputConnection->ConnectionType = ELogisticsConnectionType::Output;
}

void AConveyorActor::Tick(const float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Length = Path->GetSplineLength();
    for (FConveyorPayload& Payload : Payloads)
    {
        Payload.DistanceAlongConveyor = FMath::Min(Length, Payload.DistanceAlongConveyor + Speed * DeltaSeconds);
    }
    // Transfer at the output is an extension point for inventories, splitters, and routing rules.
}

bool AConveyorActor::TryEnqueueItem(const FItemStack& Stack)
{
    if (!Stack.IsValid() || Payloads.Num() >= MaxPayloads) return false;
    FConveyorPayload& Payload = Payloads.AddDefaulted_GetRef();
    Payload.Stack = Stack;
    return true;
}
