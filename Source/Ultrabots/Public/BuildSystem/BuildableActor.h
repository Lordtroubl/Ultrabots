#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BuildableActor.generated.h"

class UBoxComponent;
class USceneComponent;

UCLASS(Abstract, Blueprintable)
class ULTRABOTS_API ABuildableActor : public AActor
{
    GENERATED_BODY()

public:
    ABuildableActor();
    virtual void PostInitializeComponents() override;

    UFUNCTION(BlueprintPure, Category="Buildable")
    FGuid GetBuildableId() const { return BuildableId; }

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Buildable")
    bool CanBeDemolished() const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Buildable")
    void OnConstructionCompleted();

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Buildable")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Buildable")
    TObjectPtr<UBoxComponent> PlacementBounds;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Buildable")
    FText DisplayName;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, SaveGame, Category="Buildable")
    FGuid BuildableId;
};
