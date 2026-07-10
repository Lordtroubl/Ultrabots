#include "Player/CommandCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/FloatingPawnMovement.h"

ACommandCameraPawn::ACommandCameraPawn()
{
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("TacticalCamera"));
    Camera->SetupAttachment(SceneRoot);
    Camera->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
    Camera->FieldOfView = 76.0f;
    Movement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("Movement"));
    Movement->MaxSpeed = 90000.0f;
    Movement->Acceleration = 160000.0f;
    Movement->Deceleration = 180000.0f;
}

void ACommandCameraPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ACommandCameraPawn::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ACommandCameraPawn::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ACommandCameraPawn::Turn);
    PlayerInputComponent->BindAxis(TEXT("TacticalZoom"), this, &ACommandCameraPawn::Zoom);
}

void ACommandCameraPawn::MoveForward(const float Value) { AddMovementInput(GetActorForwardVector(), Value); }
void ACommandCameraPawn::MoveRight(const float Value) { AddMovementInput(GetActorRightVector(), Value); }
void ACommandCameraPawn::Turn(const float Value) { AddActorLocalRotation(FRotator(0.0f, Value, 0.0f)); }
void ACommandCameraPawn::Zoom(const float Value)
{
    if (!FMath::IsNearlyZero(Value))
    {
        FVector Location = GetActorLocation();
        Location.Z = FMath::Clamp(Location.Z - Value * 16000.0f, 35000.0f, 260000.0f);
        SetActorLocation(Location);
    }
}
