// Fill out your copyright notice in the Description page of Project Settings.


#include "WeaponBase.h"
#include "FlyingShip.h"
#include "HealthComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include <Kismet/GameplayStatics.h>

// Sets default values
AWeaponBase::AWeaponBase()
{
    // Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
    WeaponMesh->SetupAttachment(RootComponent); 
    WeaponMesh->SetSimulatePhysics(false);
    WeaponMesh->SetEnableGravity(false);
    WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    MuzzleComponent =
        CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));

    MuzzleComponent->SetupAttachment(RootComponent);
    MuzzleComponent->SetRelativeLocation(FVector(500.f, 0.f, 0.f));

}

void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();

    this->OnTakeAnyDamage.AddDynamic(this, &AWeaponBase::HandleTakeAnyDamage);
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
    FVector SpawnLocation = GetMuzzleWorldLocation();

    AShipProjectile* projectile = GetWorld()->SpawnActor<AShipProjectile>(ProjectileClass, SpawnLocation, GetActorRotation(), SpawnParams);
    CurrentMagazineAmmo--;
    if (projectile)
    {
        projectile->InitProjectile(OwningActor, GetActorForwardVector());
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

float AWeaponBase::GetProjectileSpeed() const
{
    if (!ProjectileClass)
        return 0.f;

    const AShipProjectile* CDO =
        ProjectileClass->GetDefaultObject<AShipProjectile>();

    return CDO ? CDO->ProjectileSpeed : 0.f;
}

FVector AWeaponBase::GetMuzzleWorldLocation() const
{
    return MuzzleComponent
        ? MuzzleComponent->GetComponentLocation()
        : GetActorLocation();
}

void AWeaponBase::Explode()
{
    if (ExplosionEffect)
    {
        UGameplayStatics::SpawnEmitterAtLocation(
            GetWorld(),
            ExplosionEffect,
            GetActorLocation(),
            GetActorRotation(),
            FVector(3.0f),
            true
        );
    }

    if (ExplosionSound)
    {
        UGameplayStatics::PlaySoundAtLocation(
            this,
            ExplosionSound,
            GetActorLocation()
        );
    }
}


void AWeaponBase::HandleTakeAnyDamage(AActor* DamagedActor, float DamageAmount,
    const UDamageType* DamageType,
    AController* InstigatedBy, AActor* DamageCauser)
{
    if (!OwningActor || !OwningActor->Implements<UHasHealth>())
        return;
    //UHealthComponent* healthComponent = IHasHealth::Execute_GetHealthComponent(OwningActor);
    UGameplayStatics::ApplyDamage(
        OwningActor,             // Damaged actor
        DamageAmount,              // Damage amount
        nullptr,           // Event instigator
        DamageCauser,              // Damage causer
        UDamageType::StaticClass()
    );
    //healthComponent->ApplyDamage(DamageAmount, DamageCauser);
}