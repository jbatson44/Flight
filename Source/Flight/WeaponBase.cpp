// Fill out your copyright notice in the Description page of Project Settings.


#include "WeaponBase.h"
#include "FlyingShip.h"
#include "GameFramework/ProjectileMovementComponent.h"

// Sets default values
AWeaponBase::AWeaponBase()
{
    // Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;

}

void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();
}

void AWeaponBase::Fire()
{
    if (ProjectileClass && CurrentMagazineAmmo > 0)
    {
        CurrentMagazineAmmo--;
        HandleFire();

        // ONE guaranteed broadcast
        OnAmmoChanged.Broadcast();
    }
}

void AWeaponBase::HandleFire()
{
    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.Instigator = GetInstigator();
    FVector SpawnLocation = GetActorLocation() + GetActorForwardVector() * 500.f;

    AShipProjectile* projectile = GetWorld()->SpawnActor<AShipProjectile>(ProjectileClass, SpawnLocation, GetActorRotation(), SpawnParams);
    CurrentMagazineAmmo--;
    if (projectile)
    {
        projectile->InitProjectile(OwnerShip, GetActorForwardVector());
    }
}

void AWeaponBase::Reload()
{
    if (CurrentMagazineAmmo < TotalMagazineAmmo && TotalReserveAmmo > 0)
    {
        int AmmoNeeded = TotalMagazineAmmo - CurrentMagazineAmmo;
        int AmmoToReload = FMath::Min(AmmoNeeded, CurrentReserveAmmo);
        CurrentMagazineAmmo += AmmoToReload;
		CurrentReserveAmmo -= AmmoToReload;
        OnAmmoChanged.Broadcast();
    }
}