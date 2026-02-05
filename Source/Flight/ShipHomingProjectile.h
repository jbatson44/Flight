// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ShipProjectile.h"
#include "ShipHomingProjectile.generated.h"

UCLASS()
class FLIGHT_API AShipHomingProjectile : public AShipProjectile
{
    GENERATED_BODY()

public:
    AShipHomingProjectile();
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Homing")
    float HomingAcceleration = 20000.f;

    UFUNCTION(BlueprintCallable)
    void SetHomingTarget(AActor* TargetActor);

protected:
    UPROPERTY()
    USceneComponent* HomingTargetComponent;
};
