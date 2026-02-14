// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Targetable.h"
#include "HealthComponent.h"
#include "TurretBase.generated.h"

UCLASS()
class FLIGHT_API ATurretBase : public AActor, public ITargetable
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

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	virtual FText GetTargetName_Implementation() const override;
	virtual FVector GetTargetPoint_Implementation() const override;
	virtual USceneComponent* GetTargetAnchor() const override;

	UHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
	USceneComponent* TargetAnchor;

	UFUNCTION()
	virtual void OnDeath();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	UParticleSystem* ExplosionEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	USoundBase* ExplosionSound;
	virtual void Explode();
};
