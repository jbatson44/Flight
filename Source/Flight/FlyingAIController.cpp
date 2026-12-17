// Fill out your copyright notice in the Description page of Project Settings.

#include "FlyingAIController.h"
#include "FlyingShip.h"
#include "FlyingPlayerShip.h"
#include "WeaponBase.h"
#include "Targetable.h"
#include "CanTarget.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

AFlyingAIController::AFlyingAIController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AFlyingAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	ControlledShip = Cast<AFlyingShip>(InPawn);
	TimeSinceTargetRefresh = TargetRefreshInterval; // Trigger immediate target lookup on spawn/possess
}

void AFlyingAIController::OnUnPossess()
{
	if (ControlledShip)
	{
		if (bIsFiring)
		{
			ControlledShip->StopFire();
			bIsFiring = false;
		}
		ControlledShip->ClearFlightInputs();
		ICanTarget::Execute_SetCurrentTarget(ControlledShip, nullptr);
	}

	CurrentTarget = nullptr;
	ControlledShip = nullptr;

	Super::OnUnPossess();
}

void AFlyingAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!ControlledShip)
	{
		ControlledShip = Cast<AFlyingShip>(GetPawn());
		if (!ControlledShip)
		{
			return;
		}
	}

	TimeSinceTargetRefresh += DeltaTime;
	if (TimeSinceTargetRefresh >= TargetRefreshInterval)
	{
		TimeSinceTargetRefresh = 0.f;
		RefreshTarget();
	}

	if (!IsValid(CurrentTarget))
	{
		CurrentTarget = nullptr;
		ICanTarget::Execute_SetCurrentTarget(ControlledShip, nullptr);
		ControlledShip->ClearFlightInputs();
		if (bIsFiring)
		{
			ControlledShip->StopFire();
			bIsFiring = false;
		}
		return;
	}

	UpdateFlightAndCombat(DeltaTime);
}

void AFlyingAIController::RefreshTarget()
{
	if (!ControlledShip)
	{
		CurrentTarget = nullptr;
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		CurrentTarget = nullptr;
		return;
	}

	TArray<AActor*> PlayerShips;
	UGameplayStatics::GetAllActorsOfClass(World, AFlyingPlayerShip::StaticClass(), PlayerShips);

	AActor* BestTarget = nullptr;
	// Track nearest target at any distance; firing remains gated by MaxEngagementRange
	float BestDistSq = TNumericLimits<float>::Max();
	const FVector MyLoc = ControlledShip->GetActorLocation();

	for (AActor* Candidate : PlayerShips)
	{
		if (!IsValid(Candidate) || Candidate == ControlledShip)
		{
			continue;
		}

		// Optional team check if using GenericTeamId
		if (const IGenericTeamAgentInterface* CandidateTeam = Cast<IGenericTeamAgentInterface>(Candidate))
		{
			if (CandidateTeam->GetGenericTeamId() == ControlledShip->GetGenericTeamId())
			{
				continue;
			}
		}

		const float DistSq = FVector::DistSquared(MyLoc, Candidate->GetActorLocation());
		if (DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			BestTarget = Candidate;
		}
	}

	CurrentTarget = BestTarget;
	ICanTarget::Execute_SetCurrentTarget(ControlledShip, CurrentTarget);
}

void AFlyingAIController::UpdateFlightAndCombat(float DeltaTime)
{
	const FVector ShipLoc = ControlledShip->GetActorLocation();
	const FVector TargetPos = CurrentTarget->Implements<UTargetable>()
		? ITargetable::Execute_GetTargetPoint(CurrentTarget)
		: CurrentTarget->GetActorLocation();

	FVector AimPoint = TargetPos;
	ComputeInterceptPoint(ControlledShip, CurrentTarget, AimPoint);

	const FVector ToTarget = TargetPos - ShipLoc;
	const float Distance = ToTarget.Size();
	if (Distance <= KINDA_SMALL_NUMBER)
	{
		ControlledShip->ClearFlightInputs();
		return;
	}

	// Steer toward the intercept/aim point so the AI leads a moving ship
	const FVector DesiredDir = (AimPoint - ShipLoc).GetSafeNormal();
	const FVector LocalDir = ControlledShip->GetActorTransform().InverseTransformVectorNoScale(DesiredDir);

	// LocalDir: +X forward, +Y right, +Z up
	const float YawCmd = FMath::Clamp(LocalDir.Y * YawSteeringGain, -1.f, 1.f);
	const float PitchCmd = FMath::Clamp(LocalDir.Z * PitchSteeringGain * PitchCommandSign, -1.f, 1.f);

	// Modulate throttle based on range and how well nose alignment matches DesiredDir
	const float Alignment = FMath::Max(0.f, FVector::DotProduct(ControlledShip->GetActorForwardVector(), DesiredDir));
	const float RangeDelta = (Distance - PreferredRange) / FMath::Max(1.f, PreferredRange);
	const float RangeThrottle = FMath::Clamp(RangeDelta, -0.35f, 1.f);
	const float TurnThrottleScale = FMath::Lerp(0.4f, 1.f, Alignment);
	const float ThrottleCmd = FMath::Clamp(RangeThrottle * TurnThrottleScale, -0.35f, 1.f);

	ControlledShip->SetYawInput(YawCmd);
	ControlledShip->SetPitchInput(PitchCmd);
	ControlledShip->SetRollInput(0.f); // Let AFlyingShip auto-bank smoothly into turns
	ControlledShip->SetThrottleInput(ThrottleCmd);

	// Update weapon aim point if supported and fire when within cone & range
	if (AWeaponBase* Weapon = ControlledShip->GetWeapon())
	{
		Weapon->SetAimWorldPoint(AimPoint);
	}

	const bool bInRange = Distance <= MaxEngagementRange;
	const bool bAimed = bInRange && IsAimedAtPoint(ControlledShip, AimPoint);

	if (bAimed && !bIsFiring)
	{
		ControlledShip->StartFire();
		bIsFiring = true;
	}
	else if (!bAimed && bIsFiring)
	{
		ControlledShip->StopFire();
		bIsFiring = false;
	}
}

bool AFlyingAIController::ComputeInterceptPoint(const AFlyingShip* Ship, const AActor* Target, FVector& OutAimPoint) const
{
	if (!Ship || !Target)
	{
		return false;
	}

	const FVector TargetPos = Target->Implements<UTargetable>()
		? ITargetable::Execute_GetTargetPoint(Target)
		: Target->GetActorLocation();

	const AWeaponBase* Weapon = Ship->GetWeapon();
	if (!Weapon)
	{
		OutAimPoint = TargetPos;
		return false;
	}

	const FVector ShooterPos = Weapon->GetMuzzleWorldLocation();
	const float ProjectileSpeed = Weapon->GetProjectileSpeed();
	if (ProjectileSpeed <= KINDA_SMALL_NUMBER)
	{
		OutAimPoint = TargetPos;
		return false;
	}

	const FVector ShooterVel = Ship->GetVelocity();
	const FVector TargetVel = Target->GetVelocity();
	const FVector D = TargetPos - ShooterPos;
	const FVector RelVel = TargetVel - ShooterVel;

	const float a = FVector::DotProduct(RelVel, RelVel) - ProjectileSpeed * ProjectileSpeed;
	const float b = 2.f * FVector::DotProduct(D, RelVel);
	const float c = FVector::DotProduct(D, D);

	constexpr float EPS = 1e-4f;
	float TimeToHit = -1.f;

	if (FMath::Abs(a) < EPS)
	{
		if (FMath::Abs(b) >= EPS)
		{
			const float t = -c / b;
			if (t > 0.f)
			{
				TimeToHit = t;
			}
		}
	}
	else
	{
		const float Discriminant = b * b - 4.f * a * c;
		if (Discriminant >= 0.f)
		{
			const float SqrtDisc = FMath::Sqrt(Discriminant);
			const float Denom = 2.f * a;
			const float t1 = (-b - SqrtDisc) / Denom;
			const float t2 = (-b + SqrtDisc) / Denom;

			if (t1 > 0.f) TimeToHit = t1;
			if (t2 > 0.f && (TimeToHit < 0.f || t2 < TimeToHit)) TimeToHit = t2;
		}
	}

	if (TimeToHit <= 0.f || !FMath::IsFinite(TimeToHit))
	{
		OutAimPoint = TargetPos;
		return false;
	}

	TimeToHit = FMath::Clamp(TimeToHit, 0.f, 5.f);
	OutAimPoint = TargetPos + TargetVel * TimeToHit;
	return true;
}

bool AFlyingAIController::IsAimedAtPoint(const AFlyingShip* Ship, const FVector& WorldPoint) const
{
	if (!Ship)
	{
		return false;
	}

	const AWeaponBase* Weapon = Ship->GetWeapon();
	const FVector Origin = Weapon ? Weapon->GetMuzzleWorldLocation() : Ship->GetActorLocation();
	const FVector Forward = Weapon ? Weapon->GetActorForwardVector() : Ship->GetActorForwardVector();
	const FVector ToPoint = WorldPoint - Origin;

	if (ToPoint.IsNearlyZero())
	{
		return true;
	}

	const float CosThreshold = FMath::Cos(FMath::DegreesToRadians(FireConeAngleDeg));
	const float Dot = FVector::DotProduct(Forward.GetSafeNormal(), ToPoint.GetSafeNormal());
	return Dot >= CosThreshold;
}