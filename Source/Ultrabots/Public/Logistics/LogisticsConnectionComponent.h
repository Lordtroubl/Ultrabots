#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LogisticsConnectionComponent.generated.h"

UENUM(BlueprintType)
enum class ELogisticsConnectionType : uint8
{
    Input,
    Output,
    Bidirectional
};

UCLASS(ClassGroup=(Ultrabots), BlueprintType, meta=(BlueprintSpawnableComponent))
class ULTRABOTS_API ULogisticsConnectionComponent : public USceneComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Logistics")
    ELogisticsConnectionType ConnectionType = ELogisticsConnectionType::Bidirectional;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Logistics")
    FName ConnectionTag;
};
