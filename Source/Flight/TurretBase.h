// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Targetable.h"
#include "HealthComponent.h"
#include "GenericTeamAgentInterface.h"      // For teams
#include "WeaponBase.h"
#include "CanTarget.h"
#include "HasHealth.h"
#include "TurretBase.generated.h"

UCLASS()
class FLIGHT_API ATurretBase : public APawn, public ITargetable, public IGenericTeamAgentInterface, public ICanTarget, public IHasHealth
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ATurretBase();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UHealthComponent* HealthComponent;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UStaticMeshComponent* TurretMesh;


	UPROPERTY(EditAnywhere, Category = "Combat")
	float RotationSpeed = 60.f; // degrees per second

	UPROPERTY(EditAnywhere, Category = "Combat")
	float AimToleranceDegrees = 5.f;

	float AimDotThreshold;

	UPROPERTY(VisibleAnywhere)
	USceneComponent* WeaponMount;

	UPROPERTY(EditAnywhere, Category = "Combat")
	TSubclassOf<AWeaponBase> WeaponClass;

	UPROPERTY()
	AWeaponBase* Weapon;
	UPROPERTY(EditAnywhere, Category = "Combat")
	float YawRotationSpeed = 90.f; // degrees per second
	UPROPERTY()
	AActor* CurrentTarget;
public:	
	virtual void Tick(float DeltaTime) override;

	AWeaponBase* GetWeapon() const { return Weapon; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
	USceneComponent* TargetAnchor;

	UFUNCTION()
	virtual void OnDeath(AActor* DeadActor);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	UParticleSystem* ExplosionEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	USoundBase* ExplosionSound;
	virtual void Explode();

	bool IsAimedAtTarget(AActor* Target) const;
	void RotateToward(AActor* Target, float DeltaTime);

	// ITargetable
	virtual FText GetTargetName_Implementation() const override;
	virtual FVector GetTargetPoint_Implementation() const override;
	virtual USceneComponent* GetTargetAnchor() const override;

	// ICanTarget
	virtual AActor* GetCurrentTarget_Implementation() const;
	virtual void SetCurrentTarget_Implementation(AActor* NewTarget);

	// IHasHealth
	virtual UHealthComponent* GetHealthComponent_Implementation() const override;

	// IGenericTeamAgentInterface
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Team", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 TeamId = 1;  // 0 = Player/Allies, 1+ = Enemies. Edit in BP/details.
	virtual FGenericTeamId GetGenericTeamId() const override { return FGenericTeamId(TeamId); }
};
