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

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FireRate = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	TSubclassOf<class AShipProjectile> ProjectileClass;

	AFlyingShip* OwnerShip;

	virtual void Fire();
	virtual void StartFire() { Fire(); }
	virtual void StopFire() {}
};
