// Fill out your copyright notice in the Description page of Project Settings.


#include "FlyingPlayerController.h"

AFlyingPlayerController::AFlyingPlayerController()
{
    bShowMouseCursor = false;
    bEnableClickEvents = false;
    bEnableMouseOverEvents = false;
}

void AFlyingPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    // Cache pawn reference once input is available
    ControlledShip = Cast<AFlyingPlayerShip>(GetPawn());

    check(InputComponent);

    // Bind movement axes
    InputComponent->BindAxis("MoveForward", this, &AFlyingPlayerController::MoveForward);
    InputComponent->BindAxis("MoveRight", this, &AFlyingPlayerController::MoveRight);
    InputComponent->BindAxis("MoveUp", this, &AFlyingPlayerController::MoveUp);
    InputComponent->BindAxis("Pitch", this, &AFlyingPlayerController::Pitch);
    InputComponent->BindAxis("Yaw", this, &AFlyingPlayerController::Yaw);
    InputComponent->BindAxis("Roll", this, &AFlyingPlayerController::Roll);
    InputComponent->BindAction("Fire", IE_Pressed, this, &AFlyingPlayerController::OnFire);
    InputComponent->BindAction("Target", IE_Pressed, this, &AFlyingPlayerController::OnTarget);
}

void AFlyingPlayerController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // Cache pawn (in case possession happens after begin play)
    if (!ControlledShip)
    {
        ControlledShip = Cast<AFlyingPlayerShip>(GetPawn());
    }
}

void AFlyingPlayerController::MoveForward(float Value)
{
    if (!ControlledShip) ControlledShip = Cast<AFlyingPlayerShip>(GetPawn());
    if (ControlledShip) ControlledShip->SetThrottle(Value);
    //UE_LOG(LogTemp, Warning, TEXT("MoveForward!"));
}

void AFlyingPlayerController::MoveRight(float Value)
{
    if (ControlledShip) ControlledShip->SetStrafe(Value);
    //UE_LOG(LogTemp, Warning, TEXT("MoveRight!"));
}

void AFlyingPlayerController::MoveUp(float Value)
{
    if (ControlledShip) ControlledShip->SetVerticalInput(Value);
    //UE_LOG(LogTemp, Warning, TEXT("MoveRight!"));
}

void AFlyingPlayerController::Pitch(float Value)
{
    if (ControlledShip) ControlledShip->SetPitchInput(Value);
    //UE_LOG(LogTemp, Warning, TEXT("Pitch!"));
}

void AFlyingPlayerController::Yaw(float Value)
{
    if (ControlledShip) ControlledShip->SetYawInput(Value);
    //UE_LOG(LogTemp, Warning, TEXT("Yaw!"));
}

void AFlyingPlayerController::Roll(float Value)
{
    if (ControlledShip) ControlledShip->SetRollInput(Value);
    //UE_LOG(LogTemp, Warning, TEXT("Roll!"));
}

void AFlyingPlayerController::OnFire()
{
    if (ControlledShip)
    {
        ControlledShip->Fire();
    }
}

void AFlyingPlayerController::OnTarget()
{
    if (ControlledShip)
    {
        ControlledShip->AcquireTarget();
    }
}