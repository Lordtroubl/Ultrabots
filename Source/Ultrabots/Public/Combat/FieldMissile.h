#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FieldMissile.generated.h"

class UPointLightComponent;
class UAudioComponent;
class UProjectileMovementComponent;
class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;

/** Medium-speed long-range Conduit missile with optional target homing. */
UCLASS()
class ULTRABOTS_API AFieldMissile : public AActor
{
    GENERATED_BODY()

public:
    AFieldMissile();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    void ConfigureMissile(float NewDamage, int32 NewTeamId, float NewMaximumRange,
        float NewSpeed, USceneComponent* HomingTarget);

    int32 GetTeamId() const { return TeamId; }
    AActor* GetHomingTargetActor() const { return HomingTargetActor.Get(); }
    float GetMissileSpeed() const { return MissileSpeed; }

private:
    UFUNCTION()
    void HandleImpact(UPrimitiveComponent* HitComponent, AActor* OtherActor,
        UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit);

    void Explode(AActor* DirectHitActor, const FVector& ImpactLocation);
    bool IsFriendlyActor(const AActor* Actor) const;

    UPROPERTY()
    TObjectPtr<USphereComponent> Collision;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> BodyMesh;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> NoseMesh;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> FinMeshes;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> ExhaustMesh;

    UPROPERTY()
    TObjectPtr<UPointLightComponent> ExhaustLight;

    UPROPERTY()
    TObjectPtr<UAudioComponent> FlightAudio;

    UPROPERTY()
    TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

    float Damage = 145.0f;
    float MaximumRange = 120000.0f;
    float DistanceTravelled = 0.0f;
    float MissileSpeed = 14000.0f;
    int32 TeamId = 0;
    FVector PreviousLocation = FVector::ZeroVector;
    TWeakObjectPtr<AActor> HomingTargetActor;
    bool bExploded = false;
};
