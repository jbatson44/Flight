// Fill out your copyright notice in the Description page of Project Settings.


#include "Engine/Engine.h" // For GEngine
#include "GameFramework/Actor.h"
#include "FlyingShipMovement.h"

UFlyingShipMovement::UFlyingShipMovement()
{
}

float UFlyingShipMovement::GetMaxSpeed() const
{
    float BaseSpeed = Super::GetMaxSpeed(); 
    FString DebugMsg = FString::Printf(TEXT("BaseSpeed: %.2f"),
        BaseSpeed);

    //GEngine->AddOnScreenDebugMessage(1, 0.01f, FColor::Green, DebugMsg);

    // Reduce speed when moving in more than one direction at once
    bool forward = false;
    bool backward = false;
    bool strafe = false;
    bool vertical = false;
	float newMaxSpeed = BaseSpeed;
    if (FMath::Abs(ForwardInput) > KINDA_SMALL_NUMBER)
    {
        if (ForwardInput < 0.f)
        {
			newMaxSpeed *= 0.5f; // Reduce max speed when moving backward
            backward = true;
        }
        else
        {
            forward = true;
        }
    }
    if (FMath::Abs(StrafeInput) > KINDA_SMALL_NUMBER)
    {
        strafe = true;
        newMaxSpeed *= 0.2f;
    }
    if (FMath::Abs(VerticalInput) > KINDA_SMALL_NUMBER)
    {
        vertical = true;
        newMaxSpeed *= 0.1f;
    }

    DebugMsg = FString::Printf(TEXT("newSpeed: %.2f"),
        newMaxSpeed);

    GEngine->AddOnScreenDebugMessage(1, 0.01f, FColor::Green, DebugMsg);

    return newMaxSpeed;
}