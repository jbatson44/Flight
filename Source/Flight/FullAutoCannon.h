// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WeaponBase.h"
#include "FullAutoCannon.generated.h"

/**
 * 
 */
UCLASS()
class FLIGHT_API AFullAutoCannon : public AWeaponBase
{
	GENERATED_BODY()
	
	public:
		AFullAutoCannon();
        
        virtual void HandleFire() override;

        void StartFire();
        void StopFire();

protected:
    FTimerHandle FireTimerHandle;
};
