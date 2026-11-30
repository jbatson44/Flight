// Fill out your copyright notice in the Description page of Project Settings.


#include "FlyingAiShip.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "FlyingPlayerShip.h"

AFlyingAiShip::AFlyingAiShip()
{
    PrimaryActorTick.bCanEverTick = true;

    TargetAnchor->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
}

void AFlyingAiShip::BeginPlay()
{
    Super::BeginPlay(); 
}

void AFlyingAiShip::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (TargetActor)
    {
        MoveTowardsTarget(DeltaTime);
    }
}

void AFlyingAiShip::MoveTowardsTarget(float DeltaTime)
{
    if (!TargetActor)
        return;

    const FVector Dir = (TargetActor->GetActorLocation() - GetActorLocation()).GetSafeNormal();
    const FRotator DesiredRot = Dir.Rotation();
    const FRotator NewRot = FMath::RInterpTo(GetActorRotation(), DesiredRot, DeltaTime, TurnRate);
    SetActorRotation(NewRot);

    // Use the inherited MovementComponent via APawn's movement input
    AddMovementInput(GetActorForwardVector(), 1.f);
}

FText AFlyingShip::GetTargetName_Implementation() const
{
    return FText::FromString(TEXT("Flying AI Ship"));
}