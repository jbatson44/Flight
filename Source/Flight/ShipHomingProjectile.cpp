// Fill out your copyright notice in the Description page of Project Settings.

#include "ShipHomingProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"

AShipHomingProjectile::AShipHomingProjectile()
{
	HomingAcceleration = 20000.f;
}

void AShipHomingProjectile::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!ProjectileMovement || !ProjectileMovement->bIsHomingProjectile)
        return;

    USceneComponent* TargetComp = ProjectileMovement->HomingTargetComponent.Get();
    if (!TargetComp)
        return;

    FVector ToTarget = (TargetComp->GetComponentLocation() - GetActorLocation()).GetSafeNormal();
    FVector Forward = GetActorForwardVector();

    float Dot = FVector::DotProduct(Forward, ToTarget);

    if (Dot < 0.f)
    {
        // Target is behind us  give up
        ProjectileMovement->bIsHomingProjectile = false;
        ProjectileMovement->HomingTargetComponent = nullptr;
    }
}

void AShipHomingProjectile::SetHomingTarget(AActor* TargetActor)
{
    if (!TargetActor || !ProjectileMovement)
    {
        return;
    }

    ProjectileMovement->ProjectileGravityScale = 0.f;
    ProjectileMovement->bIsHomingProjectile = true;
    ProjectileMovement->HomingAccelerationMagnitude = HomingAcceleration;
    // Create a component attached to the target to home toward
    ProjectileMovement->HomingTargetComponent = TargetActor->GetRootComponent();

}