// Fill out your copyright notice in the Description page of Project Settings.


#include "FullAutoCannon.h"
AFullAutoCannon::AFullAutoCannon()
{

	FireRate = 0.1f; // 10 shots per second
}

void AFullAutoCannon::StartFire()
{
    IsFiring = true;
    // Fire immediately
    Fire();

    // Then keep firing
    GetWorldTimerManager().SetTimer(
        FireTimerHandle,
        this,
        &AFullAutoCannon::Fire,
        FireRate,
        true
    );
}

void AFullAutoCannon::StopFire()
{
    GetWorldTimerManager().ClearTimer(FireTimerHandle);
    IsFiring = false;
}

void AFullAutoCannon::HandleFire()
{
    if (!ProjectileClass || !OwningActor)
        return;

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.Instigator = GetInstigator();

    FVector SpawnLocation = GetMuzzleWorldLocation();
    FRotator SpawnRotation = GetActorRotation();

    AShipProjectile* Projectile =
        GetWorld()->SpawnActor<AShipProjectile>(
            ProjectileClass,
            SpawnLocation,
            SpawnRotation,
            SpawnParams
        );

    if (Projectile)
    {
        GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Red, FString::Printf(TEXT("AFullAutoCannon::Fire")));
        Projectile->InitProjectile(OwningActor, GetActorForwardVector());
    }
    else
    {

        GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Red, FString::Printf(TEXT("can't fire")));
    }
}
