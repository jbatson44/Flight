// Fill out your copyright notice in the Description page of Project Settings.

#include "FlyingPlayerShip.h"

AFlyingPlayerShip::AFlyingPlayerShip()
{
	// Player flight feel defaults (inherited from AFlyingShip)
	YawTurnRateDegPerSec = 95.f;
	PitchTurnRateDegPerSec = 80.f;
	AutoBankAngleDeg = 20.f;
	AutoBankInterpSpeed = 6.f;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 500.f;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 5.f;
	SpringArm->bUsePawnControlRotation = false;
	SpringArm->bInheritPitch = true;
	SpringArm->bInheritYaw = true;
	SpringArm->bInheritRoll = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(SpringArm);
	FollowCamera->bUsePawnControlRotation = false;

	if (ShipMesh)
	{
		ShipMesh->SetUsingAbsoluteRotation(false);
	}
}

void AFlyingPlayerShip::BeginPlay()
{
	Super::BeginPlay();
}