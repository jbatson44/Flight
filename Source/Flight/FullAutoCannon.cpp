// Fill out your copyright notice in the Description page of Project Settings.


#include "FullAutoCannon.h"
AFullAutoCannon::AFullAutoCannon()
{
	FireRate = 0.1f; // 10 shots per second
}

void AFullAutoCannon::StartFire()
{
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
}

void AFullAutoCannon::HandleFire()
{
    if (!ProjectileClass || !OwnerShip)
        return;

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.Instigator = GetInstigator();

    FVector SpawnLocation = GetActorLocation() + GetActorForwardVector() * 500.f;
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
        Projectile->InitProjectile(OwnerShip, GetActorForwardVector());
    }
}
