// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WeaponBase.h"
#include "HomingMissileLauncher.generated.h"

/**
 * 
 */
UCLASS()
class FLIGHT_API AHomingMissileLauncher : public AWeaponBase
{
	GENERATED_BODY()
	public:
		AHomingMissileLauncher();
		virtual void HandleFire() override;
		virtual void Fire() override;
};
