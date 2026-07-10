#pragma once

#include "CoreMinimal.h"
#include "BuildSystem/BuildableActor.h"
#include "Inventory/ItemStack.h"
#include "ConveyorActor.generated.h"

class ULogisticsConnectionComponent;
class USplineComponent;

USTRUCT(BlueprintType)
struct ULTRABOTS_API FConveyorPayload
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conveyor")
    FItemStack Stack;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Conveyor")
    float DistanceAlongConveyor = 0.0f;
};

UCLASS(Blueprintable)
class ULTRABOTS_API AConveyorActor : public ABuildableActor
{
    GENERATED_BODY()

public:
    AConveyorActor();
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category="Conveyor")
    bool TryEnqueueItem(const FItemStack& Stack);

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Conveyor")
    TObjectPtr<USplineComponent> Path;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Conveyor")
    TObjectPtr<ULogisticsConnectionComponent> InputConnection;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Conveyor")
    TObjectPtr<ULogisticsConnectionComponent> OutputConnection;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conveyor", meta=(ClampMin="1.0", Units="cm/s"))
    float Speed = 200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conveyor", meta=(ClampMin="1"))
    int32 MaxPayloads = 8;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Conveyor")
    TArray<FConveyorPayload> Payloads;
};
