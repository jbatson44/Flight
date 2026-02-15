// Fill out your copyright notice in the Description page of Project Settings.
#include "HomingMissileLauncher.h"
#include "FlyingShip.h"
#include "ShipHomingProjectile.h"

AHomingMissileLauncher::AHomingMissileLauncher()
{
    // Set default values if needed
}
void AHomingMissileLauncher::HandleFire()
{
    if (!ProjectileClass || !OwnerShip || !OwnerShip->GetCurrentTarget())
        return;

    UE_LOG(LogTemp, Warning, TEXT("in AHomingMissileLauncher HandleFire"));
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
	AShipHomingProjectile* HomingProjectile = Cast<AShipHomingProjectile>(Projectile);
    if (HomingProjectile)
    {
		HomingProjectile->SetHomingTarget(OwnerShip->GetCurrentTarget());
        GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Red, FString::Printf(TEXT("AHomingMissileLauncher::Fire")));
        Projectile->InitProjectile(OwnerShip, GetActorForwardVector());
    }
}
void AHomingMissileLauncher::Fire()
{
    if (!ProjectileClass || !OwnerShip || !OwnerShip->GetCurrentTarget())
        return;
    if (CurrentMagazineAmmo > 0)
    {
        CurrentMagazineAmmo--;
        HandleFire();

        // ONE guaranteed broadcast
        OnAmmoChanged.Broadcast();
    }
}