#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FieldMine.generated.h"

class UPointLightComponent;
class USphereComponent;
class UStaticMeshComponent;

/** A sensor-cold mine deployed by the reconnaissance chassis. */
UCLASS(Blueprintable)
class ULTRABOTS_API AFieldMine : public AActor
{
    GENERATED_BODY()

public:
    AFieldMine();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    void ConfigureMine(int32 NewTeamId);

protected:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USphereComponent> Trigger;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> MineMesh;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UPointLightComponent> ArmedLight;

    UPROPERTY(EditAnywhere, Category="Mine")
    float TriggerRadius = 260.0f;

    UPROPERTY(EditAnywhere, Category="Mine")
    float Damage = 145.0f;

    UPROPERTY(EditAnywhere, Category="Mine")
    float ArmingDelay = 1.1f;

private:
    void Detonate(AActor* TriggeringActor);

    int32 TeamId = 0;
    float TimeAlive = 0.0f;
    bool bDetonated = false;
};
