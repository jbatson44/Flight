// Fill out your copyright notice in the Description page of Project Settings.

#include "ShipHomingProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"

AShipHomingProjectile::AShipHomingProjectile()
{
    // Use existing movement component from base class
    if (ProjectileMovement)
    {
        ProjectileMovement->bIsHomingProjectile = true;
        ProjectileMovement->HomingAccelerationMagnitude = HomingAcceleration;
    }
}

void AShipHomingProjectile::SetHomingTarget(AActor* TargetActor)
{
    if (!TargetActor || !ProjectileMovement)
    {
        return;
    }

    // Create a component attached to the target to home toward
    HomingTargetComponent = NewObject<USceneComponent>(this);
    HomingTargetComponent->RegisterComponent();

    HomingTargetComponent->AttachToComponent(
        TargetActor->GetRootComponent(),
        FAttachmentTransformRules::KeepWorldTransform
    );

    ProjectileMovement->HomingTargetComponent = HomingTargetComponent;
}