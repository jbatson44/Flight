// Fill out your copyright notice in the Description page of Project Settings.

#include "FlyingAiShip.h"

AFlyingAiShip::AFlyingAiShip()
{
	PrimaryActorTick.bCanEverTick = true;

	// AI ships default to enemy team unless configured otherwise in Blueprint/details
	TeamId = 1;

	if (TargetAnchor)
	{
		TargetAnchor->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	}
}

void AFlyingAiShip::BeginPlay()
{
	Super::BeginPlay();
}

void AFlyingAiShip::Tick(float DeltaTime)
{
	// AFlyingShip::Tick calls ApplyFlightControl(DeltaTime) using inputs set by AFlyingAIController
	Super::Tick(DeltaTime);
}

FText AFlyingAiShip::GetTargetName_Implementation() const
{
	return FText::FromString(TEXT("Flying AI Ship"));
}