// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "FlyingAIController.generated.h"

class AFlyingShip;

UENUM(BlueprintType)
enum class EAIFlightState : uint8
{
	Attack,
	BreakOff
};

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
	FVector ComputeSeparationVector() const;
	bool ApplyTerrainAvoidance(FVector& InOutDesiredDir, float& InOutThrottleCmd) const;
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

	// Distance to trigger a break-off pass away from the target
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float BreakOffRange = 5000.f;

	// Distance to re-enter an attack run after breaking off (hysteresis > BreakOffRange)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float ReengageRange = 10000.f;

	// Minimum and maximum seconds spent in a break-off pass
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float MinBreakOffDuration = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float MaxBreakOffDuration = 4.5f;

	// Minimum throttle used during sharp attack turns so fighters keep momentum
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float AttackMinThrottle = 0.85f;

	// Steering cap when turning around toward a target behind the ship (avoids spinning in place)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float RearTurnInputScale = 0.75f;

	// Radius and weight for AI-to-AI separation steering (prevents bunching up)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float SeparationRadius = 3000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float SeparationWeight = 1.25f;

	// Steering sensitivity multipliers mapping local direction components to [-1, 1]
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float YawSteeringGain = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float PitchSteeringGain = 2.5f;

	// Firing cone half-angle in degrees
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Combat")
	float FireConeAngleDeg = 12.f;

	// Cone half-angle (degrees) applied per shot on the AI's weapon
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Combat", meta = (ClampMin = "0.0", ClampMax = "30.0"))
	float AIAimSpreadDeg = 4.5f;

	// Fraction of exact intercept lead applied when aiming the weapon (1.0 = exact lead)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Combat", meta = (ClampMin = "0.0", ClampMax = "1.2"))
	float LeadAccuracy = 0.8f;

	// Radius of smooth tracking wander around the lead point (world units)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Combat", meta = (ClampMin = "0.0"))
	float AimWanderRadius = 250.f;

	// Burst firing pacing so the AI fires in readable bursts instead of continuously
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Combat", meta = (ClampMin = "0.0"))
	float MaxBurstDuration = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Combat", meta = (ClampMin = "0.0"))
	float BurstCooldownDuration = 1.4f;

	// Pitch sign convention: set to -1.f if positive PitchInput pitches nose up
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Flight")
	float PitchCommandSign = 1.f;

	// Seconds of velocity look-ahead for forward terrain/obstacle avoidance
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Avoidance")
	float AvoidanceLookAheadTime = 1.6f;

	// Minimum forward sweep distance for terrain/obstacle avoidance
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Avoidance")
	float MinAvoidanceDistance = 3000.f;

	// Sphere radius used when sweeping ahead for terrain/obstacles
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Avoidance")
	float AvoidanceProbeRadius = 250.f;

	// Minimum altitude clearance above static ground before pitching upward
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Avoidance")
	float MinGroundClearance = 2200.f;

	// Blend strength of terrain avoidance over combat steering
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Avoidance")
	float AvoidanceWeight = 2.5f;

private:
	float TimeSinceTargetRefresh = 0.f;
	bool bIsFiring = false;
	EAIFlightState FlightState = EAIFlightState::Attack;
	float BreakOffTimer = 0.f;
	float BreakOffSign = 1.f;
	float BreakOffPitchBias = 0.f;
	float AimPhaseOffset = 0.f;
	float BurstTimer = 0.f;
	bool bInBurstCooldown = false;
};