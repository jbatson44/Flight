// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "FlyingShip.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "FlyingPlayerShip.generated.h"

UCLASS()
class FLIGHT_API AFlyingPlayerShip : public AFlyingShip
{
    GENERATED_BODY()

public:
    AFlyingPlayerShip();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

public:
    // Input functions (called from PlayerController)
    void SetThrottle(float Value);
    void SetVerticalInput(float Value);
    void SetStrafe(float Value);
    void SetPitchInput(float Value);
    void SetYawInput(float Value);
    void SetRollInput(float Value);

	AActor* GetCurrentTarget() const { return CurrentTarget; }
	void SetCurrentTarget(AActor* NewTarget) { CurrentTarget = NewTarget; }
private:
    // Camera
    UPROPERTY(VisibleAnywhere)
    USpringArmComponent* SpringArm;

    UPROPERTY(VisibleAnywhere)
    UCameraComponent* FollowCamera;


    // Input state
    float ThrottleInput;
    float VerticalInput;
    float StrafeInput;
    float PitchInput;
    float YawInput;
    float RollInput;
};
