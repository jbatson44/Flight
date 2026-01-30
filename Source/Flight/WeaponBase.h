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
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int TotalReserveAmmo = 20000;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int CurrentReserveAmmo = 20000;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int TotalMagazineAmmo = 100;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int CurrentMagazineAmmo = 100;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FireRate = 0.25f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	USceneComponent* MuzzleComponent;

	virtual void HandleFire();

public:
	int GetCurrentMagazineAmmo() const { return CurrentMagazineAmmo; }
	int GetCurrentReserveAmmo() const { return CurrentReserveAmmo; }
	int GetTotalMagazineAmmo() const { return TotalMagazineAmmo; }
	int GetTotalReserveAmmo() const { return TotalReserveAmmo; }
	float GetFireRate() const { return FireRate; }
	float GetProjectileSpeed() const;
	FVector GetMuzzleWorldLocation() const;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	TSubclassOf<class AShipProjectile> ProjectileClass;

	AFlyingShip* OwnerShip;

	virtual void Fire();
	virtual void Reload();
	virtual void StartFire() { Fire(); }
	virtual void StopFire() {}


	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAmmoChanged);

	UPROPERTY(BlueprintAssignable)
	FOnAmmoChanged OnAmmoChanged;
};
