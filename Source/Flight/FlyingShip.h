// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "ShipProjectile.h"
#include "FlyingShipMovement.h"
#include "HealthComponent.h"
#include "WeaponBase.h"
#include "Targetable.h"
#include "FlyingShip.generated.h"

UCLASS()
class FLIGHT_API AFlyingShip : public APawn, public ITargetable
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	AFlyingShip();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    UStaticMeshComponent* ShipMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
    float MaxSpeed = 8000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
    float ForwardSpeedScale = 1.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
    float BackwardSpeedScale = .7f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
    float ForwardMultiSpeedScale = .65f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
    float StrafeSpeedScale = .8f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
    float VerticalSpeedScale = .6f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
    float TurnRate = 50.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
    float RollRate = 50.f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
    float YawRate = 20.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting")
    float MaxTargetRange = 20000.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
    UFlyingShipMovement* MovementComponent;

    /*UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
    TSubclassOf<class AShipProjectile> ProjectileClass;*/
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
    TSubclassOf<AWeaponBase> WeaponClass;

    AWeaponBase* Weapon;

    FRotator CurrentRotationInput;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UHealthComponent* HealthComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
    AActor* CurrentTarget;

public:
    virtual void AddThrust(float Value);
    virtual void AddVerticalThrust(float Value);
    virtual void AddStrafe(float Value);
    virtual void AddYaw(float Value);
    virtual void AddPitch(float Value);
    virtual void AddRoll(float Value);

    virtual void StartFire();
    virtual void StopFire();

    UFUNCTION()
    virtual void OnDeath();

	UHealthComponent* GetHealthComponent() const { return HealthComponent; }

	AWeaponBase* GetWeapon() const { return Weapon; }

	float GetMaxTargetRange() const { return MaxTargetRange; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    UParticleSystem* ExplosionEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    USoundBase* ExplosionSound;
    virtual void Explode();

    bool GetAimAssistPoint(FVector& OutAimPoint) const;

    AActor* GetCurrentTarget() const { return CurrentTarget; }
    void SetCurrentTarget(AActor* NewTarget) { CurrentTarget = NewTarget; }

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
    USceneComponent* TargetAnchor;


    virtual FText GetTargetName_Implementation() const override;
    virtual FVector GetTargetPoint_Implementation() const override;
    virtual USceneComponent* GetTargetAnchor() const override;

    DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponEquipped);

    UPROPERTY(BlueprintAssignable)
    FOnWeaponEquipped OnWeaponEquipped;
};
