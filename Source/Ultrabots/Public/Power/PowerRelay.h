#pragma once

#include "CoreMinimal.h"
#include "BuildSystem/BuildableActor.h"
#include "PowerRelay.generated.h"

class UPointLightComponent;
class UPowerComponent;
class UStaticMeshComponent;

/** A battlefield relay that extends wireless grid coverage from a powered neighbor. */
UCLASS(Blueprintable)
class ULTRABOTS_API APowerRelay : public ABuildableActor
{
    GENERATED_BODY()

public:
    APowerRelay();
    virtual void BeginPlay() override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        class AController* EventInstigator, AActor* DamageCauser) override;

    UFUNCTION(BlueprintCallable, Category="Power|Relay")
    void ConfigureRelay(FName NewGridId, int32 NewTeamId);

    UFUNCTION(BlueprintCallable, Category="Power|Relay")
    void SetRelayPowered(bool bNewPowered);

    UFUNCTION(BlueprintPure, Category="Power|Relay")
    bool IsRelayPowered() const { return bPowered; }

    UFUNCTION(BlueprintPure, Category="Power|Relay")
    float GetCoverageRadius() const { return CoverageRadius; }

    UFUNCTION(BlueprintPure, Category="Power|Relay")
    float GetMaximumLinkDistance() const { return MaximumLinkDistance; }

    UFUNCTION(BlueprintPure, Category="Power|Relay")
    FName GetGridId() const;

    UFUNCTION(BlueprintPure, Category="Power|Relay")
    int32 GetTeamId() const { return TeamId; }

    UFUNCTION(BlueprintPure, Category="Power|Relay")
    float GetHealthRatio() const { return MaximumHealth > 0.0f ? CurrentHealth / MaximumHealth : 0.0f; }

    float GetCurrentHealth() const { return CurrentHealth; }
    void RestoreHealth(float NewHealth);

protected:
    void RefreshStatusVisuals();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power|Relay")
    TObjectPtr<UStaticMeshComponent> MastMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power|Relay")
    TObjectPtr<UStaticMeshComponent> EmitterMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power|Relay")
    TObjectPtr<UPointLightComponent> StatusLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Power|Relay")
    TObjectPtr<UPowerComponent> Power;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Power|Relay", meta=(ClampMin="100.0"))
    float CoverageRadius = 50000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Power|Relay", meta=(ClampMin="100.0"))
    float MaximumLinkDistance = 52000.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Power|Relay")
    bool bPowered = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, SaveGame, Category="Power|Relay")
    int32 TeamId = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Power|Relay")
    float MaximumHealth = 90.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category="Power|Relay")
    float CurrentHealth = 90.0f;
};
