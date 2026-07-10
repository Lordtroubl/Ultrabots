#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "UltrabotsSaveGame.generated.h"

USTRUCT(BlueprintType)
struct ULTRABOTS_API FBuildableSaveRecord
{
    GENERATED_BODY()

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Save")
    FGuid BuildableId;

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Save")
    FSoftClassPath ActorClass;

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Save")
    FTransform Transform;

    UPROPERTY(SaveGame, BlueprintReadOnly, Category="Save")
    TArray<uint8> SerializedData;
};

USTRUCT(BlueprintType)
struct ULTRABOTS_API FRobotSaveRecord
{
    GENERATED_BODY()

    UPROPERTY(SaveGame) uint8 Role = 0;
    UPROPERTY(SaveGame) int32 TeamId = 0;
    UPROPERTY(SaveGame) FTransform Transform;
    UPROPERTY(SaveGame) float Health = 0.0f;
    UPROPERTY(SaveGame) float BatteryEnergyMWh = 0.0f;
    UPROPERTY(SaveGame) int32 RelayCharges = 0;
    UPROPERTY(SaveGame) int32 HeavyAmmo = 0;
    UPROPERTY(SaveGame) int32 MineCharges = 0;
    UPROPERTY(SaveGame) uint8 Order = 0;
    UPROPERTY(SaveGame) FVector OrderDestination = FVector::ZeroVector;
    UPROPERTY(SaveGame) float HelmIntegrity = 1.0f;
    UPROPERTY(SaveGame) float SensorIntegrity = 1.0f;
    UPROPERTY(SaveGame) float WeaponsIntegrity = 1.0f;
    UPROPERTY(SaveGame) float CommunicationsIntegrity = 1.0f;
    UPROPERTY(SaveGame) float TargetingIntegrity = 1.0f;
};

USTRUCT(BlueprintType)
struct ULTRABOTS_API FRelaySaveRecord
{
    GENERATED_BODY()

    UPROPERTY(SaveGame) FTransform Transform;
    UPROPERTY(SaveGame) FName GridId;
    UPROPERTY(SaveGame) int32 TeamId = 0;
    UPROPERTY(SaveGame) bool bPowered = false;
    UPROPERTY(SaveGame) float Health = 90.0f;
};

UCLASS()
class ULTRABOTS_API UUltrabotsSaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(SaveGame, BlueprintReadWrite, Category="Save")
    int32 SaveVersion = 2;

    UPROPERTY(SaveGame, BlueprintReadWrite, Category="Save")
    FDateTime SavedAtUtc;

    UPROPERTY(SaveGame, BlueprintReadWrite, Category="Save")
    TArray<FBuildableSaveRecord> Buildables;

    UPROPERTY(SaveGame, BlueprintReadWrite, Category="Save")
    TArray<FName> UnlockedTech;

    UPROPERTY(SaveGame, BlueprintReadWrite, Category="Save")
    TArray<FRobotSaveRecord> Robots;

    UPROPERTY(SaveGame, BlueprintReadWrite, Category="Save")
    TArray<FRelaySaveRecord> Relays;

    UPROPERTY(SaveGame, BlueprintReadWrite, Category="Save")
    int32 SelectedRobotIndex = 0;

    UPROPERTY(SaveGame, BlueprintReadWrite, Category="Save")
    uint8 BasePowerPriority = 0;
};
