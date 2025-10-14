// Fill out your copyright notice in the Description page of Project Settings.


#include "FlyingAiShip.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AFlyingAiShip::AFlyingAiShip()
{
    PrimaryActorTick.bCanEverTick = true;

    // Add movement
    MovementComp = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("MovementComp"));
    MovementComp->UpdatedComponent = RootComponent;
    MovementComp->MaxSpeed = ThrustForce;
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
    FVector Dir = (TargetActor->GetActorLocation() - GetActorLocation()).GetSafeNormal();
    FRotator DesiredRot = Dir.Rotation();
    FRotator NewRot = FMath::RInterpTo(GetActorRotation(), DesiredRot, DeltaTime, TurnRate);
    SetActorRotation(NewRot);

    AddMovementInput(GetActorForwardVector(), ThrustForce);
}