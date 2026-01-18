// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <Components/Image.h>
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
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void Tick(float DeltaTime) override;
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> CrosshairWidgetClass;

	UPROPERTY()
	UUserWidget* CrosshairWidget;

	UPROPERTY(meta = (BindWidget))
	UImage* CrosshairImage;

private:
	void MoveForward(float Value);
	void MoveUp(float Value);
	void MoveRight(float Value);
	void Pitch(float Value);
	void Yaw(float Value);
	void Roll(float Value);
	void OnFirePressed();
	void OnFireReleased();
	void OnTarget();
	void UpdateCrosshair(float DeltaTime);
	//void OnBoostPressed();
	//void FirePressed();
	class AFlyingPlayerShip* ControlledShip;
	FVector2D CrosshairScreenPos = FVector2D::ZeroVector;
};
