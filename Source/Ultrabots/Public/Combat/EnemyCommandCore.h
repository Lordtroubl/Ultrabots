#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyCommandCore.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class ULTRABOTS_API AEnemyCommandCore : public AActor
{
    GENERATED_BODY()

public:
    AEnemyCommandCore();
    virtual void BeginPlay() override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        class AController* EventInstigator, AActor* DamageCauser) override;

    float GetHealthRatio() const { return MaximumHealth > 0.0f ? CurrentHealth / MaximumHealth : 0.0f; }

protected:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> CoreMesh;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> CrownMesh;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UPointLightComponent> CoreLight;

    UPROPERTY(EditAnywhere)
    float MaximumHealth = 500.0f;

    UPROPERTY(VisibleAnywhere)
    float CurrentHealth = 500.0f;
};
