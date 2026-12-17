// Fill out your copyright notice in the Description page of Project Settings.

#include "FlyingPlayerController.h"
#include "FlyingAiShip.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "EngineUtils.h"

AFlyingPlayerController::AFlyingPlayerController()
{
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
}

void AFlyingPlayerController::BeginPlay()
{
	Super::BeginPlay();

	ControlledShip = Cast<AFlyingPlayerShip>(GetPawn());

	if (PlayerHUDClass)
	{
		PlayerHUD = CreateWidget<UPlayerHUDWidget>(this, PlayerHUDClass);
		if (PlayerHUD)
		{
			PlayerHUD->AddToViewport();
		}
	}

	if (ControlledShip)
	{
		UpdatePlayerHealthDisplay();
		ControlledShip->OnTakeAnyDamage.AddDynamic(
			this,
			&AFlyingPlayerController::OnPlayerDamaged
		);

		ControlledShip->OnWeaponEquipped.AddDynamic(
			this,
			&AFlyingPlayerController::HandleWeaponEquipped
		);

		if (ControlledShip->GetWeapon())
		{
			HandleWeaponEquipped();
		}
	}

	if (CrosshairWidgetClass)
	{
		CrosshairWidget = CreateWidget<UUserWidget>(this, CrosshairWidgetClass);
		if (CrosshairWidget)
		{
			CrosshairWidget->AddToViewport();
			CrosshairWidget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
			CrosshairImage = Cast<UImage>(CrosshairWidget->GetWidgetFromName(TEXT("CrosshairImage")));
			if (GEngine && GEngine->GameViewport)
			{
				FVector2D ViewportSize;
				GEngine->GameViewport->GetViewportSize(ViewportSize);
				if (ViewportSize.X > 0.f && ViewportSize.Y > 0.f)
				{
					const float ViewportScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
					CrosshairScreenPos = (ViewportSize * 0.5f) / ViewportScale;
					CrosshairWidget->SetPositionInViewport(CrosshairScreenPos, false);
				}
			}
		}
	}

	if (TargetIndicatorClass)
	{
		TargetIndicatorWidget = CreateWidget<UUserWidget>(this, TargetIndicatorClass);
		if (TargetIndicatorWidget)
		{
			TargetIndicatorWidget->AddToViewport();
			TargetIndicatorWidget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
			TargetIndicatorWidget->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (AimTargetClass)
	{
		AimTargetWidget = CreateWidget<UUserWidget>(this, AimTargetClass);
		if (AimTargetWidget)
		{
			AimTargetWidget->AddToViewport();
			AimTargetWidget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));
			AimTargetWidget->SetVisibility(ESlateVisibility::Hidden);
		}
	}
}

void AFlyingPlayerController::HandleWeaponEquipped()
{
	if (ControlledShip && ControlledShip->GetWeapon())
	{
		ControlledShip->GetWeapon()->OnAmmoChanged.RemoveDynamic(
			this,
			&AFlyingPlayerController::HandleAmmoChanged
		);
		ControlledShip->GetWeapon()->OnAmmoChanged.AddDynamic(
			this,
			&AFlyingPlayerController::HandleAmmoChanged
		);
		UpdatePlayerAmmoDisplay();
	}
}

void AFlyingPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	check(InputComponent);

	InputComponent->BindAxis("MoveForward", this, &AFlyingPlayerController::MoveForward);
	InputComponent->BindAxis("MoveRight", this, &AFlyingPlayerController::MoveRight);
	InputComponent->BindAxis("MoveUp", this, &AFlyingPlayerController::MoveUp);
	InputComponent->BindAxis("Pitch", this, &AFlyingPlayerController::Pitch);
	InputComponent->BindAxis("Yaw", this, &AFlyingPlayerController::Yaw);
	InputComponent->BindAxis("Roll", this, &AFlyingPlayerController::Roll);

	InputComponent->BindAction("Fire", IE_Pressed, this, &AFlyingPlayerController::OnFirePressed);
	InputComponent->BindAction("Fire", IE_Released, this, &AFlyingPlayerController::OnFireReleased);
	InputComponent->BindAction("SetTarget", IE_Pressed, this, &AFlyingPlayerController::LockTarget);
	InputComponent->BindAction("ClearTarget", IE_Pressed, this, &AFlyingPlayerController::ClearTarget);
	InputComponent->BindAction("Reload", IE_Pressed, this, &AFlyingPlayerController::Reload);
}

void AFlyingPlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!ControlledShip)
	{
		ControlledShip = Cast<AFlyingPlayerShip>(GetPawn());
		if (!ControlledShip)
		{
			return;
		}
	}

	UpdateVirtualJoystick(DeltaTime);
	UpdateCrosshair(DeltaTime);
	UpdateTargetCandidate();
	UpdateTargetIndicator();
	UpdateAimIndicator(DeltaTime);
}

void AFlyingPlayerController::UpdateVirtualJoystick(float DeltaTime)
{
	// VirtualCursorOffset stays where moved until the player moves back toward center.
	const float MaxRadius = FMath::Max(1.f, MouseControlRadius);
	float Distance = VirtualCursorOffset.Size();

	if (Distance > MaxRadius)
	{
		VirtualCursorOffset = VirtualCursorOffset.GetSafeNormal() * MaxRadius;
		Distance = MaxRadius;
	}

	const float ClampedDeadZone = FMath::Clamp(MouseDeadZone, 0.f, MaxRadius - 1.f);
	if (Distance <= ClampedDeadZone)
	{
		ControlledShip->SetYawInput(0.f);
		ControlledShip->SetPitchInput(0.f);
		return;
	}

	const float EffectiveRadius = FMath::Max(1.f, MaxRadius - ClampedDeadZone);
	const float NormalizedMag = FMath::Clamp((Distance - ClampedDeadZone) / EffectiveRadius, 0.f, 1.f);
	const float ShapedMag = FMath::Pow(NormalizedMag, FMath::Max(0.1f, StickResponseExponent));

	const FVector2D StickDir = VirtualCursorOffset / Distance;
	const FVector2D StickOutput = StickDir * ShapedMag;

	// Moving mouse up increases Y in typical axis bindings; negate to pitch nose up.
	const float PitchSign = bInvertPitch ? 1.f : -1.f;

	ControlledShip->SetYawInput(StickOutput.X);
	ControlledShip->SetPitchInput(StickOutput.Y * PitchSign);
}

void AFlyingPlayerController::MoveForward(float Value)
{
	if (ControlledShip) ControlledShip->SetThrottleInput(Value);
}

void AFlyingPlayerController::MoveRight(float Value)
{
	if (ControlledShip) ControlledShip->SetStrafeInput(Value);
}

void AFlyingPlayerController::MoveUp(float Value)
{
	if (ControlledShip) ControlledShip->SetVerticalInput(Value);
}

void AFlyingPlayerController::Yaw(float Value)
{
	VirtualCursorOffset.X += Value * MouseSensitivity;
}

void AFlyingPlayerController::Pitch(float Value)
{
	VirtualCursorOffset.Y += Value * MouseSensitivity;
}

void AFlyingPlayerController::Roll(float Value)
{
	if (ControlledShip) ControlledShip->SetRollInput(Value);
}

void AFlyingPlayerController::OnFirePressed()
{
	if (ControlledShip)
	{
		ControlledShip->StartFire();
	}
}

void AFlyingPlayerController::OnFireReleased()
{
	if (ControlledShip)
	{
		ControlledShip->StopFire();
	}
}
void AFlyingPlayerController::UpdateCrosshair(float DeltaTime)
{
	if (!CrosshairWidget || !ControlledShip || !GEngine || !GEngine->GameViewport)
		return;

	FVector2D ViewportSize;
	GEngine->GameViewport->GetViewportSize(ViewportSize);
	if (ViewportSize.X <= 0.f || ViewportSize.Y <= 0.f)
		return;

	const float ViewportScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
	const FVector2D CenterUnscaled = (ViewportSize * 0.5f) / ViewportScale;

	const float CrosshairPitchSign = bInvertPitch ? -1.f : 1.f;
	const FVector2D AdjustedOffset(VirtualCursorOffset.X, VirtualCursorOffset.Y * CrosshairPitchSign);
	const FVector2D DesiredUnscaledPos = CenterUnscaled + (AdjustedOffset / ViewportScale);

	CrosshairScreenPos = FMath::Vector2DInterpTo(CrosshairScreenPos, DesiredUnscaledPos, DeltaTime, 15.f);
	CrosshairWidget->SetPositionInViewport(CrosshairScreenPos, false);
	CrosshairWidget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));

	UWorld* World = GetWorld();
	if (!World)
		return;

	// Deproject crosshair position (in pixel space) to a world ray
	const FVector2D CrosshairPixelPos = CrosshairScreenPos * ViewportScale;
	FVector RayOrigin;
	FVector RayDir;
	if (!DeprojectScreenPositionToWorld(CrosshairPixelPos.X, CrosshairPixelPos.Y, RayOrigin, RayDir))
		return;

	const float MaxRange = ControlledShip->GetMaxTargetRange();
	const FVector TraceEnd = RayOrigin + RayDir * MaxRange;

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(ControlledShip);
	if (ControlledShip->GetWeapon())
	{
		Params.AddIgnoredActor(ControlledShip->GetWeapon());
	}
	Params.bTraceComplex = true;

	const bool bHit = World->LineTraceSingleByChannel(
		HitResult,
		RayOrigin,
		TraceEnd,
		ECC_Visibility,
		Params
	);

	FVector LeadWorldPoint = FVector::ZeroVector;
	const bool bHasLead = ControlledShip->GetAimAssistPoint(LeadWorldPoint);
	AActor* CurrentTarget = ICanTarget::Execute_GetCurrentTarget(ControlledShip);

	FVector AimWorldPos = bHit ? HitResult.ImpactPoint : TraceEnd;
	if (bHasLead && (!bHit || HitResult.GetActor() == CurrentTarget))
	{
		// Place the aim point at the intercept depth along the camera ray to avoid camera-to-muzzle parallax
		const float LeadDepth = FVector::Distance(RayOrigin, LeadWorldPoint);
		AimWorldPos = RayOrigin + RayDir * LeadDepth;
	}

	AimWorldPos = ApplySoftAimAssist(AimWorldPos, LeadWorldPoint, bHasLead);

	if (AWeaponBase* Weapon = ControlledShip->GetWeapon())
	{
		Weapon->SetAimWorldPoint(AimWorldPos);

		const FVector WeaponLocation = Weapon->GetActorLocation();
		const FRotator TargetRotation = UKismetMathLibrary::FindLookAtRotation(WeaponLocation, AimWorldPos);
		const FRotator NewRotation = FMath::RInterpTo(Weapon->GetActorRotation(), TargetRotation, DeltaTime, 15.f);
		Weapon->SetActorRotation(NewRotation);
	}
}
void AFlyingPlayerController::UpdateTargetIndicator()
{
	if (!TargetIndicatorWidget)
		return;

	AActor* TargetActor = ControlledShip ? ICanTarget::Execute_GetCurrentTarget(ControlledShip) : nullptr;
	if (!TargetActor || !TargetActor->Implements<UTargetable>())
	{
		TargetIndicatorWidget->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	const FVector WorldPos = ITargetable::Execute_GetTargetPoint(TargetActor);

	FVector2D ScreenPos;
	if (!ProjectWorldLocationToScreen(WorldPos, ScreenPos))
	{
		TargetIndicatorWidget->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	const float ViewportScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
	TargetIndicatorWidget->SetVisibility(ESlateVisibility::Visible);
	TargetIndicatorWidget->SetPositionInViewport(ScreenPos / ViewportScale, false);
}

void AFlyingPlayerController::UpdatePlayerHealthDisplay()
{
	if (!ControlledShip || !PlayerHUD)
		return;

	UHealthComponent* HealthComp = IHasHealth::Execute_GetHealthComponent(ControlledShip);
	if (!HealthComp)
		return;

	PlayerHUD->SetPlayerHealth(HealthComp->GetHealthPercentage());
}

void AFlyingPlayerController::LockTarget()
{
	if (PendingTarget &&
		ControlledShip &&
		PendingTarget != ICanTarget::Execute_GetCurrentTarget(ControlledShip))
	{
		ClearTarget();
		ICanTarget::Execute_SetCurrentTarget(ControlledShip, PendingTarget);

		PendingTarget->OnDestroyed.AddDynamic(
			this,
			&AFlyingPlayerController::OnTargetDestroyed
		);

		if (PendingTarget->Implements<UTargetable>() && PlayerHUD)
		{
			PlayerHUD->ShowTargetHealth();
			UpdateTargetHealthDisplay();
			PendingTarget->OnTakeAnyDamage.AddDynamic(
				this,
				&AFlyingPlayerController::OnTargetDamaged
			);
		}

		PendingTarget = nullptr;

		if (TargetIndicatorWidget)
		{
			TargetIndicatorWidget->SetVisibility(ESlateVisibility::Visible);
		}
	}
}

void AFlyingPlayerController::Reload()
{
	if (ControlledShip && ControlledShip->GetWeapon())
	{
		ControlledShip->GetWeapon()->Reload();
	}
}

void AFlyingPlayerController::ClearTarget()
{
	if (!ControlledShip)
		return;

	AActor* CurrentTarget = ICanTarget::Execute_GetCurrentTarget(ControlledShip);
	if (CurrentTarget)
	{
		if (PlayerHUD)
		{
			PlayerHUD->HideTargetHealth();
		}
		CurrentTarget->OnDestroyed.RemoveDynamic(
			this,
			&AFlyingPlayerController::OnTargetDestroyed
		);
		CurrentTarget->OnTakeAnyDamage.RemoveDynamic(
			this,
			&AFlyingPlayerController::OnTargetDamaged
		);
	}

	ICanTarget::Execute_SetCurrentTarget(ControlledShip, nullptr);

	if (TargetIndicatorWidget)
	{
		TargetIndicatorWidget->SetVisibility(ESlateVisibility::Hidden);
	}
}

void AFlyingPlayerController::UpdateTargetCandidate()
{
	PendingTarget = nullptr;

	if (!ControlledShip)
		return;

	const float ViewportScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
	const FVector2D CrosshairPixelPos = CrosshairScreenPos * ViewportScale;
	float BestDistSq = TargetLockRadiusPixels * TargetLockRadiusPixels;

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Candidate = *It;
		if (!Candidate || Candidate == ControlledShip)
			continue;

		if (!Candidate->Implements<UTargetable>())
			continue;

		const float WorldDist = FVector::Distance(
			ControlledShip->GetActorLocation(),
			Candidate->GetActorLocation()
		);

		if (WorldDist > MaxTargetDistance)
			continue;

		FVector2D EnemyScreenPos;
		if (!ProjectWorldLocationToScreen(Candidate->GetActorLocation(), EnemyScreenPos))
			continue;

		const float ScreenDistSq = FVector2D::DistSquared(EnemyScreenPos, CrosshairPixelPos);
		if (ScreenDistSq < BestDistSq)
		{
			BestDistSq = ScreenDistSq;
			PendingTarget = Candidate;
		}
	}
}

void AFlyingPlayerController::OnTargetDestroyed(AActor* DestroyedActor)
{
	if (ControlledShip && DestroyedActor == ICanTarget::Execute_GetCurrentTarget(ControlledShip))
	{
		ClearTarget();
	}
}

void AFlyingPlayerController::OnPlayerDamaged(
	AActor* DamagedActor,
	float Damage,
	const UDamageType* DamageType,
	AController* InstigatedBy,
	AActor* DamageCauser
)
{
	UpdatePlayerHealthDisplay();
}

void AFlyingPlayerController::HandleAmmoChanged()
{
	UpdatePlayerAmmoDisplay();
}

void AFlyingPlayerController::OnTargetDamaged(
	AActor* DamagedActor,
	float Damage,
	const UDamageType* DamageType,
	AController* InstigatedBy,
	AActor* DamageCauser
)
{
	UpdateTargetHealthDisplay();
}

void AFlyingPlayerController::UpdateTargetHealthDisplay()
{
	if (!ControlledShip || !PlayerHUD)
		return;

	AActor* Target = ICanTarget::Execute_GetCurrentTarget(ControlledShip);
	if (!Target)
		return;

	if (Target->Implements<UTargetable>())
	{
		PlayerHUD->SetTargetName(ITargetable::Execute_GetTargetName(Target));
	}

	UHealthComponent* HealthComp = Target->FindComponentByClass<UHealthComponent>();
	if (!HealthComp)
	{
		PlayerHUD->SetTargetHealth(0.f);
		return;
	}

	PlayerHUD->SetTargetHealth(HealthComp->GetHealthPercentage());
}

void AFlyingPlayerController::UpdatePlayerAmmoDisplay()
{
	if (ControlledShip && PlayerHUD && ControlledShip->GetWeapon())
	{
		const int32 MagazineAmmo = ControlledShip->GetWeapon()->GetCurrentMagazineAmmo();
		const int32 ReserveAmmo = ControlledShip->GetWeapon()->GetCurrentReserveAmmo();
		PlayerHUD->SetPlayerAmmo(MagazineAmmo, ReserveAmmo);
	}
}

void AFlyingPlayerController::UpdateAimIndicator(float DeltaTime)
{
	if (!AimTargetWidget)
		return;

	if (!ControlledShip || !PlayerHUD)
	{
		AimTargetWidget->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	AActor* Target = ICanTarget::Execute_GetCurrentTarget(ControlledShip);
	if (!Target)
	{
		AimTargetWidget->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	FVector AimWorldPoint = FVector::ZeroVector;
	const bool bHasLead = ControlledShip->GetAimAssistPoint(AimWorldPoint);

	if (!bHasLead)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				104,
				0.f,
				FColor::Orange,
				TEXT("Indicator Source: Hidden (No Valid Intercept)")
			);
		}
		AimTargetWidget->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			104,
			0.f,
			FColor::Green,
			TEXT("Indicator Source: Lead Point")
		);
	}

	FVector2D ScreenPos;
	if (!ProjectWorldLocationToScreen(AimWorldPoint, ScreenPos))
	{
		AimTargetWidget->SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	const float ViewportScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
	AimScreenPos = ScreenPos / ViewportScale;
	AimTargetWidget->SetVisibility(ESlateVisibility::Visible);
	AimTargetWidget->SetPositionInViewport(AimScreenPos, false);
}

// In FlyingPlayerController.cpp
FVector AFlyingPlayerController::ApplySoftAimAssist(const FVector& RawAimWorldPoint, const FVector& LeadWorldPoint, bool bHasValidLead) const
{
	if (!bEnableSoftAimAssist || !bHasValidLead || SoftAimAssistStrength <= 0.f || SoftAimAssistRadiusPixels <= 0.f)
	{
		return RawAimWorldPoint;
	}

	FVector2D LeadScreenPos = FVector2D::ZeroVector;
	const bool bProjected = ProjectWorldLocationToScreen(LeadWorldPoint, LeadScreenPos);
	if (!bProjected)
	{
		return RawAimWorldPoint;
	}

	const float ViewportScale = FMath::Max(0.01f, UWidgetLayoutLibrary::GetViewportScale(this));
	const FVector2D LeadUnscaledPos = LeadScreenPos / ViewportScale;
	const float UiDistance = FVector2D::Distance(CrosshairScreenPos, LeadUnscaledPos);
	if (UiDistance > SoftAimAssistRadiusPixels)
	{
		return RawAimWorldPoint;
	}

	// Hold full assist strength inside the inner plateau, then smoothly taper to 0 at the outer edge
	const float FullLockRadius = SoftAimAssistRadiusPixels * FMath::Clamp(SoftAimAssistFullLockRatio, 0.f, 0.99f);
	float ProximityFactor = 1.f;
	if (UiDistance > FullLockRadius)
	{
		const float TaperSpan = FMath::Max(KINDA_SMALL_NUMBER, SoftAimAssistRadiusPixels - FullLockRadius);
		const float T = FMath::Clamp((UiDistance - FullLockRadius) / TaperSpan, 0.f, 1.f);
		ProximityFactor = FMath::InterpEaseInOut(1.f, 0.f, T, 2.f);
	}

	const float BlendAlpha = FMath::Clamp(ProximityFactor * SoftAimAssistStrength, 0.f, 1.f);
	return FMath::Lerp(RawAimWorldPoint, LeadWorldPoint, BlendAlpha);
}