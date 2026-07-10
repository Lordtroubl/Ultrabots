#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "CommandCameraPawn.generated.h"

class UCameraComponent;
class UFloatingPawnMovement;
class USceneComponent;

UCLASS()
class ULTRABOTS_API ACommandCameraPawn : public APawn
{
    GENERATED_BODY()

public:
    ACommandCameraPawn();
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
    void MoveForward(float Value);
    void MoveRight(float Value);
    void Turn(float Value);
    void Zoom(float Value);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UFloatingPawnMovement> Movement;
};
