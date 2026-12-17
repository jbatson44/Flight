// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShipProjectile.h"
#include "WeaponBase.generated.h"
class AFlyingShip;
UCLASS()
class FLIGHT_API AWeaponBase : public AActor
{
	GENERATED_BODY()
	
public:	
	AWeaponBase();

protected:
	virtual void BeginPlay() override;

	// Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UStaticMeshComponent* WeaponMesh;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	USceneComponent* MuzzleComponent;

	// Ammo properties
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int TotalReserveAmmo = 20000;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int CurrentReserveAmmo = 20000;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int TotalMagazineAmmo = 100;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int CurrentMagazineAmmo = 100;

	// Firing properties
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FireRate = 0.25f;
	virtual void HandleFire();

	bool IsFiring;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|FireMode")
	bool bAutomaticFire = false;

	FTimerHandle AutoFireTimerHandle;

	FVector ComputeShotDirection(const FVector& SpawnLocation) const;

public:
	UFUNCTION()
	void HandleTakeAnyDamage(AActor* DamagedActor, float DamageAmount,
		const UDamageType* DamageType,
		AController* InstigatedBy, AActor* DamageCauser);
	// AMMO
	int GetCurrentMagazineAmmo() const { return CurrentMagazineAmmo; }
	int GetCurrentReserveAmmo() const { return CurrentReserveAmmo; }
	int GetTotalMagazineAmmo() const { return TotalMagazineAmmo; }
	int GetTotalReserveAmmo() const { return TotalReserveAmmo; }

	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAmmoChanged);
	UPROPERTY(BlueprintAssignable)
	FOnAmmoChanged OnAmmoChanged;

	// Projectile properties
	float GetFireRate() const { return FireRate; }
	float GetProjectileSpeed() const;
	float GetProjectileLifeTime() const;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	TSubclassOf<class AShipProjectile> ProjectileClass;

	// Firing and reloading
	virtual void Fire();
	virtual void Reload();
	virtual void StartFire();
	virtual void StopFire();

	void SetAimWorldPoint(const FVector& NewAimPoint)
	{
		AimWorldPoint = NewAimPoint;
		bHasAimWorldPoint = true;
	}

	void ClearAimWorldPoint()
	{
		bHasAimWorldPoint = false;
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (ClampMin = "0.0", ClampMax = "45.0"))
	float AimSpreadDeg = 0.f;

	void SetAimSpreadDeg(float NewSpreadDeg)
	{
		AimSpreadDeg = FMath::Max(0.f, NewSpreadDeg);
	}

	// Under protected: or private:
	FVector AimWorldPoint = FVector::ZeroVector;
	bool bHasAimWorldPoint = false;

	// Muzzle
	FVector GetMuzzleWorldLocation() const;
	AActor* OwningActor;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	UParticleSystem* ExplosionEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	USoundBase* ExplosionSound;
	virtual void Explode();


	bool GetIsFiring() { return IsFiring; }
};
