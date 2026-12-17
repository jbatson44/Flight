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

void AWeaponBase::StartFire()
{
    if (IsFiring)
        return;

    IsFiring = true;
    Fire();

    if (bAutomaticFire && FireRate > 0.f)
    {
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().SetTimer(
                AutoFireTimerHandle,
                this,
                &AWeaponBase::Fire,
                FireRate,
                true
            );
        }
    }
}

void AWeaponBase::StopFire()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(AutoFireTimerHandle);
    }
    IsFiring = false;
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
    UWorld* World = GetWorld();
    if (!World || !ProjectileClass)
        return;

    const FVector SpawnLocation = GetMuzzleWorldLocation();
    const FVector ShotDirection = ComputeShotDirection(SpawnLocation);
    const FRotator SpawnRotation = ShotDirection.Rotation();

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.Instigator = GetInstigator();

    AShipProjectile* Projectile = World->SpawnActor<AShipProjectile>(
        ProjectileClass,
        SpawnLocation,
        SpawnRotation,
        SpawnParams
    );

    if (Projectile)
    {
        Projectile->InitProjectile(OwningActor, ShotDirection);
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

float AWeaponBase::GetProjectileLifeTime() const
{
    if (!ProjectileClass)
        return 0.f;

    const AShipProjectile* CDO =
        ProjectileClass->GetDefaultObject<AShipProjectile>();

    return CDO ? CDO->LifeTime : 0.f;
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

// In WeaponBase.cpp
FVector AWeaponBase::ComputeShotDirection(const FVector& SpawnLocation) const
{
    FVector Direction = GetActorForwardVector();

    if (bHasAimWorldPoint)
    {
        const FVector ToAim = AimWorldPoint - SpawnLocation;
        const float Distance = ToAim.Size();

        if (Distance > KINDA_SMALL_NUMBER)
        {
            const float Speed = FMath::Max(GetProjectileSpeed(), KINDA_SMALL_NUMBER);

            // Projectiles inherit the owning ship's velocity (FinalVelocity = Dir * Speed + V).
            // Solve |ToAim - V * t| = Speed * t for t > 0 so FinalVelocity * t == ToAim.
            const FVector InheritedVelocity = OwningActor
                ? OwningActor->GetVelocity()
                : FVector::ZeroVector;

            const float a = FVector::DotProduct(InheritedVelocity, InheritedVelocity) - Speed * Speed;
            const float b = -2.f * FVector::DotProduct(ToAim, InheritedVelocity);
            const float c = FVector::DotProduct(ToAim, ToAim);

            constexpr float EPS = 1e-4f;
            float TimeToAim = -1.f;

            if (FMath::Abs(a) < EPS)
            {
                if (FMath::Abs(b) >= EPS)
                {
                    const float LinearT = -c / b;
                    if (LinearT > 0.f)
                    {
                        TimeToAim = LinearT;
                    }
                }
            }
            else
            {
                const float Discriminant = b * b - 4.f * a * c;
                if (Discriminant >= 0.f)
                {
                    const float SqrtDisc = FMath::Sqrt(Discriminant);
                    const float Denom = 2.f * a;
                    const float t1 = (-b - SqrtDisc) / Denom;
                    const float t2 = (-b + SqrtDisc) / Denom;

                    if (t1 > 0.f) TimeToAim = t1;
                    if (t2 > 0.f && (TimeToAim < 0.f || t2 < TimeToAim)) TimeToAim = t2;
                }
            }

            if (TimeToAim > 0.f && FMath::IsFinite(TimeToAim))
            {
                const FVector RequiredLaunch = ToAim - InheritedVelocity * TimeToAim;
                if (!RequiredLaunch.IsNearlyZero())
                {
                    Direction = RequiredLaunch.GetSafeNormal();
                }
                else
                {
                    Direction = ToAim.GetSafeNormal();
                }
            }
            else
            {
                // Fallback when ship speed exceeds projectile speed away from AimWorldPoint
                const FVector FallbackLaunch = ToAim.GetSafeNormal() * Speed - InheritedVelocity;
                Direction = !FallbackLaunch.IsNearlyZero()
                    ? FallbackLaunch.GetSafeNormal()
                    : ToAim.GetSafeNormal();
            }
        }
    }

    if (AimSpreadDeg > KINDA_SMALL_NUMBER)
    {
        Direction = FMath::VRandCone(Direction.GetSafeNormal(), FMath::DegreesToRadians(AimSpreadDeg));
    }

    return Direction.GetSafeNormal();
}