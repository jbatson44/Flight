// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "FlyingShipMovement.generated.h"

/**
 * 
 */
UCLASS()
class FLIGHT_API UFlyingShipMovement : public UFloatingPawnMovement
{
	GENERATED_BODY()

public:
    float ForwardInput = 0.f;
    float VerticalInput = 0.f;
    float StrafeInput = 0.f;

    UFlyingShipMovement();

    // Tuning variable: multiplier when moving diagonally
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
    float ForwardStrafeSpeedScale = 0.4f;
    // Tuning variable: multiplier when moving diagonally
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
    float ForwardVerticalSpeedScale = 0.3f;

    virtual float GetMaxSpeed() const override;

};
