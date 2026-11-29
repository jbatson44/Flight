// Fill out your copyright notice in the Description page of Project Settings.

#include "FlyingPlayerShip.h"

AFlyingPlayerShip::AFlyingPlayerShip()
{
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

void AFlyingPlayerShip::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	AddThrust(ThrottleInput);
	AddVerticalThrust(VerticalInput);
	AddStrafe(StrafeInput);

	// Continuous turn rate proportional to normalized virtual joystick deflection
	const float YawDelta = YawInput * YawTurnRateDegPerSec * DeltaTime;
	const float PitchDelta = PitchInput * PitchTurnRateDegPerSec * DeltaTime;

	if (!FMath::IsNearlyZero(YawDelta) || !FMath::IsNearlyZero(PitchDelta))
	{
		AddActorLocalRotation(FRotator(PitchDelta, YawDelta, 0.f), true);
	}

	// Smoothly bank into yaw turns while preserving manual roll input
	const float TargetBankRoll = -YawInput * AutoBankAngleDeg;
	const float NextBankRoll = FMath::FInterpTo(CurrentAutoBankRoll, TargetBankRoll, DeltaTime, AutoBankInterpSpeed);
	const float BankDelta = NextBankRoll - CurrentAutoBankRoll;
	CurrentAutoBankRoll = NextBankRoll;

	const float ManualRollDelta = FMath::IsNearlyZero(RollInput) ? 0.f : (RollInput * YawTurnRateDegPerSec * DeltaTime);
	const float TotalRollDelta = BankDelta + ManualRollDelta;

	if (!FMath::IsNearlyZero(TotalRollDelta))
	{
		AddActorLocalRotation(FRotator(0.f, 0.f, TotalRollDelta), true);
	}
}

void AFlyingPlayerShip::SetThrottle(float Value) { ThrottleInput = FMath::Clamp(Value, -1.f, 1.f); }
void AFlyingPlayerShip::SetStrafe(float Value) { StrafeInput = FMath::Clamp(Value, -1.f, 1.f); }
void AFlyingPlayerShip::SetVerticalInput(float Value) { VerticalInput = FMath::Clamp(Value, -1.f, 1.f); }
void AFlyingPlayerShip::SetPitchInput(float Value) { PitchInput = FMath::Clamp(Value, -1.f, 1.f); }
void AFlyingPlayerShip::SetYawInput(float Value) { YawInput = FMath::Clamp(Value, -1.f, 1.f); }
void AFlyingPlayerShip::SetRollInput(float Value) { RollInput = FMath::Clamp(Value, -1.f, 1.f); }