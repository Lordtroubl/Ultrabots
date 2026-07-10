#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyTurret.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class ULTRABOTS_API AEnemyTurret : public AActor
{
    GENERATED_BODY()

public:
    AEnemyTurret();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        class AController* EventInstigator, AActor* DamageCauser) override;

protected:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> BaseMesh;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> TurretHead;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UPointLightComponent> WeaponLight;

    UPROPERTY(EditAnywhere)
    float MaximumHealth = 110.0f;

    UPROPERTY(VisibleAnywhere)
    float CurrentHealth = 110.0f;

    UPROPERTY(EditAnywhere)
    float AttackRange = 45000.0f;

    UPROPERTY(EditAnywhere)
    float AttackDamage = 28.0f;

    UPROPERTY(EditAnywhere)
    float FireInterval = 3.6f;

private:
    float FireCooldown = 0.0f;
};
