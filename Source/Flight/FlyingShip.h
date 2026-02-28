// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "ShipProjectile.h"
#include "FlyingShipMovement.h"
#include "HealthComponent.h"
#include "GenericTeamAgentInterface.h"      // For teams
#include "WeaponBase.h"
#include "Targetable.h"
#include "CanTarget.h"
#include "HasHealth.h"
#include "FlyingShip.generated.h"

UCLASS()
class FLIGHT_API AFlyingShip : public APawn, public ITargetable, public IGenericTeamAgentInterface, public ICanTarget, public IHasHealth
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	AFlyingShip();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

	// Components
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    UStaticMeshComponent* ShipMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UHealthComponent* HealthComponent;

	// Flight maneuvering properties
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

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
    UFlyingShipMovement* MovementComponent;

	// Combat properties
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
    TSubclassOf<AWeaponBase> WeaponClass;

    AWeaponBase* Weapon;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting")
    float MaxTargetRange = 20000.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
    AActor* CurrentTarget;


public:
	// Movement input functions
    virtual void AddThrust(float Value);
    virtual void AddVerticalThrust(float Value);
    virtual void AddStrafe(float Value);
    virtual void AddYaw(float Value);
    virtual void AddPitch(float Value);
    virtual void AddRoll(float Value);

    virtual void StartFire();
    virtual void StopFire();

    UFUNCTION()
    virtual void OnDeath(AActor* DeadActor);

    // Getters
	AWeaponBase* GetWeapon() const { return Weapon; }
	float GetMaxTargetRange() const { return MaxTargetRange; }
    bool GetAimAssistPoint(FVector& OutAimPoint) const;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    UParticleSystem* ExplosionEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
    USoundBase* ExplosionSound;
    virtual void Explode();


    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
    USceneComponent* TargetAnchor;

    DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponEquipped);

    UPROPERTY(BlueprintAssignable)
    FOnWeaponEquipped OnWeaponEquipped;

    // ICanTarget
    virtual AActor* GetCurrentTarget_Implementation() const;
    virtual void SetCurrentTarget_Implementation(AActor* NewTarget);

    // ITargetable
    virtual FText GetTargetName_Implementation() const override;
    virtual FVector GetTargetPoint_Implementation() const override;
    virtual USceneComponent* GetTargetAnchor() const override;

    // IHasHealth
    virtual UHealthComponent* GetHealthComponent_Implementation() const override;

    // IGenericTeamAgentInterface
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Team", meta = (ClampMin = "0", ClampMax = "255"))
    uint8 TeamId = 1;  // 0 = Player/Allies, 1+ = Enemies. Edit in BP/details.
    virtual FGenericTeamId GetGenericTeamId() const override { return FGenericTeamId(TeamId); }
};
