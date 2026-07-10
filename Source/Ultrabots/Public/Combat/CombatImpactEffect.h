#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CombatImpactEffect.generated.h"

class UPointLightComponent;
class UAudioComponent;
class USceneComponent;
class UStaticMeshComponent;

/** Short-lived code-built flash, shockwave, and debris burst used by every weapon impact. */
UCLASS()
class ULTRABOTS_API ACombatImpactEffect : public AActor
{
    GENERATED_BODY()

public:
    ACombatImpactEffect();
    virtual void Tick(float DeltaSeconds) override;

    void ConfigureEffect(const FLinearColor& NewColor, float NewRadius, bool bNewHeavyImpact);
    static ACombatImpactEffect* SpawnEffect(UWorld* World, const FVector& Location,
        const FLinearColor& Color, float Radius, bool bHeavyImpact = false);

private:
    UPROPERTY()
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> FlashMesh;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> ShockwaveMesh;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> SparkMeshes;

    UPROPERTY()
    TObjectPtr<UPointLightComponent> ImpactLight;

    UPROPERTY()
    TObjectPtr<UAudioComponent> ImpactAudio;

    float Age = 0.0f;
    float Lifetime = 0.58f;
    float EffectRadius = 260.0f;
    bool bHeavyImpact = false;
};
