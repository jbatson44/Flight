// Fill out your copyright notice in the Description page of Project Settings.

#include "FlyingAIController.h"
#include "FlyingShip.h"
#include "FlyingPlayerShip.h"
#include "WeaponBase.h"
#include "Targetable.h"
#include "CanTarget.h"
#include "Engine/World.h"
#include "EngineUtils.h"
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
	FlightState = EAIFlightState::Attack;
	BreakOffTimer = 0.f;
	BreakOffSign = FMath::RandBool() ? 1.f : -1.f;
	BreakOffPitchBias = FMath::FRandRange(-0.4f, 0.4f);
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

	if (BestTarget != CurrentTarget)
	{
		FlightState = EAIFlightState::Attack;
		BreakOffTimer = 0.f;
	}

	CurrentTarget = BestTarget;
	ICanTarget::Execute_SetCurrentTarget(ControlledShip, CurrentTarget);
}

FVector AFlyingAIController::ComputeSeparationVector() const
{
	if (!ControlledShip || SeparationRadius <= KINDA_SMALL_NUMBER)
	{
		return FVector::ZeroVector;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return FVector::ZeroVector;
	}

	const FVector MyLoc = ControlledShip->GetActorLocation();
	const float RadiusSq = SeparationRadius * SeparationRadius;
	FVector Separation = FVector::ZeroVector;

	for (TActorIterator<AFlyingShip> It(World); It; ++It)
	{
		const AFlyingShip* OtherShip = *It;
		if (!IsValid(OtherShip) || OtherShip == ControlledShip || OtherShip == CurrentTarget)
		{
			continue;
		}

		const FVector Offset = MyLoc - OtherShip->GetActorLocation();
		const float DistSq = Offset.SizeSquared();
		if (DistSq > KINDA_SMALL_NUMBER && DistSq < RadiusSq)
		{
			const float Dist = FMath::Sqrt(DistSq);
			const float Weight = 1.f - (Dist / SeparationRadius);
			Separation += (Offset / Dist) * Weight;
		}
	}

	return Separation;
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

	// State transitions with hysteresis: Attack pass -> Break-Off -> Re-Engage
	if (FlightState == EAIFlightState::Attack)
	{
		if (Distance <= BreakOffRange)
		{
			FlightState = EAIFlightState::BreakOff;
			BreakOffTimer = 0.f;
			BreakOffSign = FMath::RandBool() ? 1.f : -1.f;
			BreakOffPitchBias = FMath::FRandRange(-0.45f, 0.45f);
		}
	}
	else // EAIFlightState::BreakOff
	{
		BreakOffTimer += DeltaTime;
		const bool bClearedMinTime = BreakOffTimer >= MinBreakOffDuration;
		const bool bOutsideReengage = Distance >= FMath::Max(BreakOffRange + 100.f, ReengageRange);
		const bool bTimedOut = BreakOffTimer >= MaxBreakOffDuration && Distance > BreakOffRange;

		if ((bClearedMinTime && bOutsideReengage) || bTimedOut)
		{
			FlightState = EAIFlightState::Attack;
			BreakOffTimer = 0.f;
		}
	}

	FVector DesiredDir = (AimPoint - ShipLoc).GetSafeNormal();
	if (FlightState == EAIFlightState::BreakOff)
	{
		const FVector AwayFromTarget = (ShipLoc - TargetPos).GetSafeNormal();
		FVector Lateral = FVector::CrossProduct(AwayFromTarget, FVector::UpVector);
		if (Lateral.IsNearlyZero())
		{
			Lateral = FVector::CrossProduct(AwayFromTarget, FVector::RightVector);
		}
		Lateral = Lateral.GetSafeNormal();

		// Smoothly weave during break-off so chased ships fly evasive arcs instead of straight lines
		const float Weave = FMath::Sin(BreakOffTimer * 2.2f);
		const float LateralScale = (0.65f + 0.35f * Weave) * BreakOffSign;
		const float VerticalScale = BreakOffPitchBias + 0.25f * FMath::Cos(BreakOffTimer * 1.7f);
		DesiredDir = (AwayFromTarget + Lateral * LateralScale + FVector::UpVector * VerticalScale).GetSafeNormal();
	}

	const FVector Separation = ComputeSeparationVector();
	if (!Separation.IsNearlyZero())
	{
		const FVector BlendedDir = DesiredDir + Separation * SeparationWeight;
		if (!BlendedDir.IsNearlyZero())
		{
			DesiredDir = BlendedDir.GetSafeNormal();
		}
	}

	const FVector LocalDir = ControlledShip->GetActorTransform().InverseTransformVectorNoScale(DesiredDir);

	// LocalDir: +X forward, +Y right, +Z up
	float YawCmd = FMath::Clamp(LocalDir.Y * YawSteeringGain, -1.f, 1.f);
	float PitchCmd = FMath::Clamp(LocalDir.Z * PitchSteeringGain * PitchCommandSign, -1.f, 1.f);

	// When target/escape vector is behind the ship, carve a smooth wide turn instead of spinning in place
	if (LocalDir.X < 0.f)
	{
		const float TurnScale = FMath::Clamp(RearTurnInputScale, 0.2f, 1.f);
		const FVector2D LateralDir(LocalDir.Y, LocalDir.Z);
		if (LateralDir.SizeSquared() < 0.0625f)
		{
			YawCmd = BreakOffSign * TurnScale;
		}
		else
		{
			const FVector2D TurnDir = LateralDir.GetSafeNormal();
			YawCmd = TurnDir.X * TurnScale;
			PitchCmd = TurnDir.Y * PitchCommandSign * TurnScale;
		}
	}

	float ThrottleCmd = 1.f;
	if (FlightState == EAIFlightState::Attack && LocalDir.X >= 0.f)
	{
		const float Alignment = FMath::Max(0.f, FVector::DotProduct(ControlledShip->GetActorForwardVector(), DesiredDir));
		ThrottleCmd = FMath::Lerp(AttackMinThrottle, 1.f, Alignment);
	}

	ControlledShip->SetYawInput(YawCmd);
	ControlledShip->SetPitchInput(PitchCmd);
	ControlledShip->SetRollInput(0.f); // Let AFlyingShip auto-bank smoothly into turns
	ControlledShip->SetThrottleInput(ThrottleCmd);

	// Update weapon aim point if supported and fire only during Attack within cone & range
	if (AWeaponBase* Weapon = ControlledShip->GetWeapon())
	{
		Weapon->SetAimWorldPoint(AimPoint);
	}

	const bool bInRange = Distance <= MaxEngagementRange;
	const bool bAimed = (FlightState == EAIFlightState::Attack) && bInRange && IsAimedAtPoint(ControlledShip, AimPoint);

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