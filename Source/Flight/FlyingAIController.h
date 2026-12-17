// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "FlyingAIController.generated.h"

class AFlyingShip;

UCLASS()
class FLIGHT_API AFlyingAIController : public AAIController
{
	GENERATED_BODY()

public:
	AFlyingAIController();

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void Tick(float DeltaTime) override;

protected:
	void RefreshTarget();
	void UpdateFlightAndCombat(float DeltaTime);
	bool ComputeInterceptPoint(const AFlyingShip* Ship, const AActor* Target, FVector& OutAimPoint) const;
	bool IsAimedAtPoint(const AFlyingShip* Ship, const FVector& WorldPoint) const;

	UPROPERTY(Transient)
	TObjectPtr<AFlyingShip> ControlledShip;

	UPROPERTY(Transient)
	TObjectPtr<AActor> CurrentTarget;

	// How often to search for / re-evaluate targets (seconds)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Targeting")
	float TargetRefreshInterval = 0.35f;

	// Maximum engagement range in world units
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Targeting")
	float MaxEngagementRange = 15000.f;

	// Desired follow/orbit distance behind or near the target
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float PreferredRange = 1400.f;

	// Steering sensitivity multipliers mapping local direction components to [-1, 1]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float YawSteeringGain = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float PitchSteeringGain = 2.5f;

	// Firing cone half-angle in degrees
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Combat")
	float FireConeAngleDeg = 12.f;

	// Pitch sign convention: set to -1.f if positive PitchInput pitches nose up
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float PitchCommandSign = 1.f;

private:
	float TimeSinceTargetRefresh = 0.f;
	bool bIsFiring = false;
};