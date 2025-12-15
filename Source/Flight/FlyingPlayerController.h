// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "FlyingPlayerShip.h"
#include "FlyingPlayerController.generated.h"

/**
 * 
 */
UCLASS()
class FLIGHT_API AFlyingPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	AFlyingPlayerController();

protected:
	virtual void SetupInputComponent() override;
	virtual void Tick(float DeltaTime) override;

private:
	void MoveForward(float Value);
	void MoveUp(float Value);
	void MoveRight(float Value);
	void Pitch(float Value);
	void Yaw(float Value);
	void Roll(float Value);
	void OnFire();
	void OnTarget();
	//void OnBoostPressed();
	//void FirePressed();
	class AFlyingPlayerShip* ControlledShip;
};
