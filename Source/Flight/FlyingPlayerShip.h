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

	// Continuous turn rates in degrees per second at full stick deflection
	UPROPERTY(EditAnywhere, Category = "Flight|Turn Rate")
	float YawTurnRateDegPerSec = 95.f;

	UPROPERTY(EditAnywhere, Category = "Flight|Turn Rate")
	float PitchTurnRateDegPerSec = 80.f;

	// Optional roll induced by yaw input (degrees)
	UPROPERTY(EditAnywhere, Category = "Flight|Turn Rate")
	float AutoBankAngleDeg = 20.f;

	UPROPERTY(EditAnywhere, Category = "Flight|Turn Rate")
	float AutoBankInterpSpeed = 6.f;

private:
	UPROPERTY(VisibleAnywhere)
	USpringArmComponent* SpringArm;

	UPROPERTY(VisibleAnywhere)
	UCameraComponent* FollowCamera;

	float ThrottleInput = 0.f;
	float VerticalInput = 0.f;
	float StrafeInput = 0.f;
	float PitchInput = 0.f;
	float YawInput = 0.f;
	float RollInput = 0.f;

	float CurrentAutoBankRoll = 0.f;
};