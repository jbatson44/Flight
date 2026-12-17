// Fill out your copyright notice in the Description page of Project Settings.

#include "FlyingShip.h"
#include "FlyingShipMovement.h"
#include "HealthComponent.h"
#include "WeaponBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "DrawDebugHelpers.h"

AFlyingShip::AFlyingShip()
{
	PrimaryActorTick.bStartWithTickEnabled = true;
	SetActorTickEnabled(true);
	PrimaryActorTick.bCanEverTick = true;

	SetCanBeDamaged(true);

	ShipMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShipMesh"));
	RootComponent = ShipMesh;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (MeshAsset.Succeeded())
	{
		ShipMesh->SetStaticMesh(MeshAsset.Object);
		ShipMesh->SetRelativeScale3D(FVector(1.0f));
	}

	MovementComponent = CreateDefaultSubobject<UFlyingShipMovement>(TEXT("MovementComponent"));
	if (MovementComponent)
	{
		MovementComponent->UpdatedComponent = RootComponent;
		MovementComponent->MaxSpeed = MaxSpeed;
	}

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	CurrentTarget = nullptr;

	TargetAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("TargetAnchor"));
	TargetAnchor->SetupAttachment(RootComponent);
}

void AFlyingShip::BeginPlay()
{
	Super::BeginPlay();

	if (MovementComponent)
	{
		MovementComponent->MaxSpeed = MaxSpeed;
	}

	if (HealthComponent)
	{
		HealthComponent->OnDeath.AddDynamic(this, &AFlyingShip::OnDeath);
	}

	if (WeaponClass)
	{
		FActorSpawnParameters Params;
		Params.Owner = this;

		Weapon = GetWorld()->SpawnActor<AWeaponBase>(WeaponClass, Params);

		if (Weapon)
		{
			Weapon->OwningActor = this;
			Weapon->AttachToComponent(ShipMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("MuzzleSocket"));
			OnWeaponEquipped.Broadcast();
		}
	}
}

void AFlyingShip::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	ApplyFlightControl(DeltaTime);
}

void AFlyingShip::ApplyFlightControl(float DeltaTime)
{
	AddThrust(ThrottleInput);
	AddVerticalThrust(VerticalInput);
	AddStrafe(StrafeInput);

	const float YawDelta = YawInput * YawTurnRateDegPerSec * DeltaTime;
	const float PitchDelta = PitchInput * PitchTurnRateDegPerSec * DeltaTime;

	if (!FMath::IsNearlyZero(YawDelta) || !FMath::IsNearlyZero(PitchDelta))
	{
		AddActorLocalRotation(FRotator(PitchDelta, YawDelta, 0.0f), true);
	}

	const float TargetBankRoll = -YawInput * AutoBankAngleDeg;
	const float NextBankRoll = FMath::FInterpTo(CurrentAutoBankRoll, TargetBankRoll, DeltaTime, AutoBankInterpSpeed);
	const float BankDelta = NextBankRoll - CurrentAutoBankRoll;
	CurrentAutoBankRoll = NextBankRoll;

	const float ManualRollDelta = FMath::IsNearlyZero(RollInput) ? 0.0f : (RollInput * RollRateDegPerSec * DeltaTime);
	const float TotalRollDelta = BankDelta + ManualRollDelta;

	if (!FMath::IsNearlyZero(TotalRollDelta))
	{
		AddActorLocalRotation(FRotator(0.0f, 0.0f, TotalRollDelta), true);
	}
}

void AFlyingShip::SetThrottleInput(float Value) { ThrottleInput = FMath::Clamp(Value, -1.0f, 1.0f); }
void AFlyingShip::SetStrafeInput(float Value) { StrafeInput = FMath::Clamp(Value, -1.0f, 1.0f); }
void AFlyingShip::SetVerticalInput(float Value) { VerticalInput = FMath::Clamp(Value, -1.0f, 1.0f); }
void AFlyingShip::SetPitchInput(float Value) { PitchInput = FMath::Clamp(Value, -1.0f, 1.0f); }
void AFlyingShip::SetYawInput(float Value) { YawInput = FMath::Clamp(Value, -1.0f, 1.0f); }
void AFlyingShip::SetRollInput(float Value) { RollInput = FMath::Clamp(Value, -1.0f, 1.0f); }

void AFlyingShip::ClearFlightInputs()
{
	ThrottleInput = 0.0f;
	StrafeInput = 0.0f;
	VerticalInput = 0.0f;
	PitchInput = 0.0f;
	YawInput = 0.0f;
	RollInput = 0.0f;
}

void AFlyingShip::AddThrust(float Value)
{
	if (!MovementComponent) return;

	MovementComponent->ForwardInput = Value;

	if (!FMath::IsNearlyZero(Value))
	{
		const float SpeedScale = (Value < 0.0f) ? BackwardSpeedScale : ForwardSpeedScale;
		AddMovementInput(GetActorForwardVector(), Value * SpeedScale);
	}
}

void AFlyingShip::AddVerticalThrust(float Value)
{
	if (!MovementComponent) return;

	MovementComponent->VerticalInput = Value;

	if (!FMath::IsNearlyZero(Value))
	{
		AddMovementInput(GetActorUpVector(), Value * VerticalSpeedScale);
	}
}

void AFlyingShip::AddStrafe(float Value)
{
	if (!MovementComponent) return;

	MovementComponent->StrafeInput = Value;

	if (!FMath::IsNearlyZero(Value))
	{
		AddMovementInput(GetActorRightVector(), Value * StrafeSpeedScale);
	}
}

void AFlyingShip::AddYaw(float Value)
{
	AddActorLocalRotation(FRotator(0.0f, Value * YawTurnRateDegPerSec * GetWorld()->GetDeltaSeconds(), 0.0f), true);
}

void AFlyingShip::AddPitch(float Value)
{
	AddActorLocalRotation(FRotator(Value * PitchTurnRateDegPerSec * GetWorld()->GetDeltaSeconds(), 0.0f, 0.0f), true);
}

void AFlyingShip::AddRoll(float Value)
{
	AddActorLocalRotation(FRotator(0.0f, 0.0f, Value * RollRateDegPerSec * GetWorld()->GetDeltaSeconds()), true);
}

void AFlyingShip::StartFire()
{
	if (Weapon)
	{
		Weapon->StartFire();
	}
}

void AFlyingShip::StopFire()
{
	if (Weapon)
	{
		Weapon->StopFire();
	}
}

void AFlyingShip::OnDeath(AActor* DeadActor)
{
	Explode();
	if (Weapon)
	{
		Weapon->Explode();
		Weapon->Destroy();
	}
	Destroy();
}

void AFlyingShip::Explode()
{
	if (ExplosionEffect)
	{
		UGameplayStatics::SpawnEmitterAtLocation(
			GetWorld(),
			ExplosionEffect,
			GetActorLocation(),
			GetActorRotation(),
			FVector(3.0f),
			true
		);
	}

	if (ExplosionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			this,
			ExplosionSound,
			GetActorLocation()
		);
	}
}

bool AFlyingShip::GetAimAssistPoint(FVector& OutAimPoint) const
{
	if (!CurrentTarget || !Weapon)
		return false;

	auto LogFail = [](const TCHAR* Reason)
		{
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(
					101,
					0.f,
					FColor::Red,
					FString::Printf(TEXT("AimAssist FALSE: %s"), Reason)
				);
			}
		};

	if (!CurrentTarget->Implements<UTargetable>())
	{
		LogFail(TEXT("Target missing ITargetable"));
		return false;
	}

	const FVector ShooterPos = Weapon->GetMuzzleWorldLocation();
	const FVector ShooterVelocity = GetVelocity();
	const FVector TargetPos = ITargetable::Execute_GetTargetPoint(CurrentTarget);
	const FVector TargetVelocity = CurrentTarget->GetVelocity();
	const float ProjectileSpeed = Weapon->GetProjectileSpeed();

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			102,
			0.f,
			FColor::Yellow,
			FString::Printf(
				TEXT("Speed=%.0f | TgtVel=%.0f | ShipVel=%.0f"),
				ProjectileSpeed,
				TargetVelocity.Size(),
				ShooterVelocity.Size()
			)
		);
	}

	if (ProjectileSpeed <= KINDA_SMALL_NUMBER)
	{
		LogFail(TEXT("ProjectileSpeed <= 0"));
		return false;
	}

	const FVector D = TargetPos - ShooterPos;
	const FVector RelativeVelocity = TargetVelocity - ShooterVelocity;

	const float a = FVector::DotProduct(RelativeVelocity, RelativeVelocity) - ProjectileSpeed * ProjectileSpeed;
	const float b = 2.f * FVector::DotProduct(D, RelativeVelocity);
	const float c = FVector::DotProduct(D, D);

	constexpr float EPS = 1e-4f;
	float t = TNumericLimits<float>::Max();

	if (FMath::Abs(a) < EPS)
	{
		if (FMath::Abs(b) < EPS)
			return false;

		const float LinearT = -c / b;
		if (LinearT > 0.f)
		{
			t = LinearT;
		}
	}
	else
	{
		const float Discriminant = b * b - 4.f * a * c;
		if (Discriminant < 0.f)
			return false;

		const float SqrtDisc = FMath::Sqrt(Discriminant);
		const float Denominator = 2.f * a;

		const float t1 = (-b - SqrtDisc) / Denominator;
		const float t2 = (-b + SqrtDisc) / Denominator;

		if (t1 > 0.f) t = t1;
		if (t2 > 0.f && t2 < t) t = t2;
	}

	if (t == TNumericLimits<float>::Max() || t <= 0.f || !FMath::IsFinite(t))
	{
		LogFail(TEXT("Invalid or non-positive t"));
		return false;
	}

	const float ProjectileLifeTime = Weapon->GetProjectileLifeTime();
	if (ProjectileLifeTime > 0.f && t > ProjectileLifeTime)
	{
		LogFail(TEXT("Intercept exceeds projectile lifespan"));
		return false;
	}
	else if (ProjectileLifeTime <= 0.f)
	{
		constexpr float MaxLeadTime = 5.f;
		t = FMath::Clamp(t, 0.f, MaxLeadTime);
	}

	OutAimPoint = TargetPos + TargetVelocity * t;
	DrawDebugSphere(GetWorld(), OutAimPoint, 60.f, 12, FColor::Cyan, false, -1.f, 0, 3.f);
	DrawDebugLine(GetWorld(), ShooterPos, OutAimPoint, FColor::Green, false, -1.f, 0, 2.f);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			103,
			0.f,
			FColor::Cyan,
			FString::Printf(TEXT("AimAssist TRUE | t=%.3fs | LeadOffset=%.0f"), t, (OutAimPoint - TargetPos).Size())
		);
	}

	return true;
}

FText AFlyingShip::GetTargetName_Implementation() const
{
	return FText::FromString(TEXT("Flying Ship"));
}

FVector AFlyingShip::GetTargetPoint_Implementation() const
{
	return TargetAnchor ? TargetAnchor->GetComponentLocation() : GetActorLocation();
}

USceneComponent* AFlyingShip::GetTargetAnchor() const
{
	return TargetAnchor;
}

AActor* AFlyingShip::GetCurrentTarget_Implementation() const
{
	return CurrentTarget;
}

void AFlyingShip::SetCurrentTarget_Implementation(AActor* NewTarget)
{
	CurrentTarget = NewTarget;
}

UHealthComponent* AFlyingShip::GetHealthComponent_Implementation() const
{
	return HealthComponent;
}