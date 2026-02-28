// Fill out your copyright notice in the Description page of Project Settings.

#include "FlyingPlayerController.h"
#include "FlyingAiShip.h"
#include "Blueprint/UserWidget.h"
#include <Blueprint/WidgetLayoutLibrary.h>
#include "Components/CanvasPanelSlot.h"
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
        // Bind health
        UpdatePlayerHealthDisplay();
        ControlledShip->OnTakeAnyDamage.AddDynamic(
            this,
            &AFlyingPlayerController::OnPlayerDamaged
        );

        ControlledShip->OnWeaponEquipped.AddDynamic(
            this,
            &AFlyingPlayerController::HandleWeaponEquipped
        );
    }

    if (CrosshairWidgetClass)
    {
        CrosshairWidget = CreateWidget(this, CrosshairWidgetClass);
        if (CrosshairWidget)
        {
            CrosshairWidget->AddToViewport();
            CrosshairImage = Cast<UImage>(CrosshairWidget->GetWidgetFromName("CrosshairImage"));

        }
    }

    if (TargetIndicatorClass)
    {
        TargetIndicatorWidget = CreateWidget<UUserWidget>(
            this,
            TargetIndicatorClass
        );

        if (TargetIndicatorWidget)
        {
            TargetIndicatorWidget->AddToViewport();
            TargetIndicatorWidget->SetVisibility(ESlateVisibility::Hidden);
        }
    }

    if (AimTargetClass)
    {
        AimTargetWidget = CreateWidget<UUserWidget>(
            this,
            AimTargetClass
        );

        if (AimTargetWidget)
        {
            AimTargetWidget->AddToViewport();
            AimTargetWidget->SetVisibility(ESlateVisibility::Hidden);
        }
    }
}

void AFlyingPlayerController::HandleWeaponEquipped()
{
    ControlledShip->GetWeapon()->OnAmmoChanged.AddDynamic(
        this,
        &AFlyingPlayerController::HandleAmmoChanged
    );

    UpdatePlayerAmmoDisplay();
}

void AFlyingPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    // Cache pawn reference once input is available
    //ControlledShip = Cast<AFlyingPlayerShip>(GetPawn());

    check(InputComponent);

    // Bind movement axes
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

    //if (!ControlledShip)
    //    return;

    //// Clamp virtual cursor to circle
    //float Distance = VirtualCursorOffset.Size();

    //if (Distance > MouseControlRadius)
    //{
    //    VirtualCursorOffset =
    //        VirtualCursorOffset.GetSafeNormal() * MouseControlRadius;
    //    Distance = MouseControlRadius;
    //}

    //// Dead zone
    //if (Distance < MouseDeadZone)
    //{
    //    ControlledShip->SetPitchInput(0.f);
    //    ControlledShip->SetYawInput(0.f);
    //}
    //else
    //{
    //    FVector2D Normalized =
    //        VirtualCursorOffset / MouseControlRadius;

    //    float YawInput = Normalized.X;
    //    float PitchInput = Normalized.Y;

    //    ControlledShip->SetYawInput(YawInput);
    //    ControlledShip->SetPitchInput(PitchInput);
    //}

    UpdateCrosshair(DeltaTime);
    UpdateTargetCandidate();
    UpdateTargetIndicator();
    UpdateAimIndicator(DeltaTime);
}

void AFlyingPlayerController::MoveForward(float Value)
{
   // if (!ControlledShip) ControlledShip = Cast<AFlyingPlayerShip>(GetPawn());
    if (ControlledShip) ControlledShip->SetThrottle(Value);
}

void AFlyingPlayerController::MoveRight(float Value)
{
    if (ControlledShip) ControlledShip->SetStrafe(Value);
}

void AFlyingPlayerController::MoveUp(float Value)
{
    if (ControlledShip) ControlledShip->SetVerticalInput(Value);
}


//void AFlyingPlayerController::Yaw(float Value)
//{
//    VirtualCursorOffset.X += Value * MouseSensitivity;
//}
//
//void AFlyingPlayerController::Pitch(float Value)
//{
//    VirtualCursorOffset.Y += Value * MouseSensitivity;
//}

void AFlyingPlayerController::Pitch(float Value)
{
    if (ControlledShip) ControlledShip->SetPitchInput(Value);
}

void AFlyingPlayerController::Yaw(float Value)
{
    if (ControlledShip) ControlledShip->SetYawInput(Value);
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
    if (!CrosshairImage || !ControlledShip)
        return;

    UWorld* World = GetWorld();
    if (!World)
        return;

    const FVector Start = ControlledShip->GetActorLocation();
    const FVector Forward = ControlledShip->GetActorForwardVector();
    const FVector TraceEnd = Start + Forward * ControlledShip->GetMaxTargetRange();

    FHitResult HitResult;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(ControlledShip);
    Params.AddIgnoredActor(ControlledShip->GetWeapon());
    Params.bTraceComplex = true;

    bool bHit = World->LineTraceSingleByChannel(
        HitResult,
        Start,
        TraceEnd,
        ECC_Visibility,
        Params
    );

    // Final aim point
    const FVector AimWorldPos = bHit ? HitResult.ImpactPoint : TraceEnd;

	// KEEP: Ship aiming debug line
    /*DrawDebugLine(
        World,
        Start,
        AimWorldPos,
        bHit ? FColor::Green : FColor::Red,
        false,
        0.f,
        0,
        2.f
    );*/

    FVector2D TargetScreenPos;
    if (ProjectWorldLocationToScreen(AimWorldPos, TargetScreenPos))
    {
        CrosshairScreenPos = FMath::Vector2DInterpTo(CrosshairScreenPos, TargetScreenPos, DeltaTime, 10.f);

        // Move the widget
        CrosshairWidget->SetPositionInViewport(CrosshairScreenPos, false);
        CrosshairWidget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));

        // Smooth interpolation
        if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(CrosshairImage->Slot))
        {
			// TODO: change crosshair appearance based on hit result
            
        }
    }
}

void AFlyingPlayerController::UpdateTargetIndicator()
{
    if (!ControlledShip || !ICanTarget::Execute_GetCurrentTarget(ControlledShip) || !TargetIndicatorWidget)
        return;

    AActor* TargetActor = ICanTarget::Execute_GetCurrentTarget(ControlledShip);

    if (!TargetActor || !TargetActor->Implements<UTargetable>())
        return;

    FVector WorldPos = ITargetable::Execute_GetTargetPoint(TargetActor);

    FVector2D ScreenPos;
    if (ProjectWorldLocationToScreen(WorldPos, ScreenPos))
    {
        const float ViewportScale =
            UWidgetLayoutLibrary::GetViewportScale(this);

        ScreenPos /= ViewportScale;

        TargetIndicatorWidget->SetPositionInViewport(
            ScreenPos,
            false
        );
    }
}

void AFlyingPlayerController::LockTarget()
{
    if (PendingTarget &&
        ControlledShip &&
        PendingTarget != ICanTarget::Execute_GetCurrentTarget(ControlledShip))
    {
        ClearTarget();
        ICanTarget::Execute_SetCurrentTarget(ControlledShip, PendingTarget);

        // Bind to destruction event
        PendingTarget->OnDestroyed.AddDynamic(
            this,
            &AFlyingPlayerController::OnTargetDestroyed
        );

        if (PendingTarget->Implements<UTargetable>())
        {
            PlayerHUD->ShowTargetHealth();
            UpdateTargetHealthDisplay();
            PendingTarget->OnTakeAnyDamage.AddDynamic(
                this,
                &AFlyingPlayerController::OnTargetDamaged
            );
        }

        PendingTarget = nullptr;

        // Switch indicator to "locked" state
        TargetIndicatorWidget->SetVisibility(ESlateVisibility::Visible);

        // Optional: play sound, haptic, etc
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
        PlayerHUD->HideTargetHealth();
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

    FVector2D CrosshairPos = CrosshairScreenPos;
    float BestDistSq = TargetLockRadiusPixels * TargetLockRadiusPixels;

    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        AActor* Candidate = *It;
        if (!Candidate || Candidate == ControlledShip)
            continue;

        if (!Candidate->Implements<UTargetable>())
            continue;

        // World distance check
        float WorldDist = FVector::Distance(
            ControlledShip->GetActorLocation(),
            Candidate->GetActorLocation()
        );

        if (WorldDist > MaxTargetDistance)
            continue;

        FVector2D EnemyScreenPos;
        if (!ProjectWorldLocationToScreen(
            Candidate->GetActorLocation(),
            EnemyScreenPos))
            continue;

        float ScreenDistSq =
            FVector2D::DistSquared(EnemyScreenPos, CrosshairPos);

        if (ScreenDistSq < BestDistSq)
        {
            BestDistSq = ScreenDistSq;
            PendingTarget = Candidate;
        }
    }
}

void AFlyingPlayerController::OnTargetDestroyed(AActor* DestroyedActor)
{
    // Safety check: only react if this is OUR target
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

void AFlyingPlayerController::UpdatePlayerHealthDisplay() {
    if (ControlledShip && PlayerHUD)
    {
        float HealthPercent = IHasHealth::Execute_GetHealthComponent(ControlledShip)->GetHealthPercentage();
        PlayerHUD->SetPlayerHealth(HealthPercent);
    }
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

    float HealthPercent = HealthComp->GetHealthPercentage();

    PlayerHUD->SetTargetHealth(HealthPercent);
}

void AFlyingPlayerController::UpdatePlayerAmmoDisplay()
{
    if (ControlledShip && PlayerHUD && ControlledShip->GetWeapon())
    {
        int magazineAmmo = ControlledShip->GetWeapon()->GetCurrentMagazineAmmo();
        int reserveAmmo = ControlledShip->GetWeapon()->GetCurrentReserveAmmo();
        PlayerHUD->SetPlayerAmmo(magazineAmmo, reserveAmmo);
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

    FVector AimPoint;
    if (!ControlledShip->GetAimAssistPoint(AimPoint))
    {
        AimPoint = ITargetable::Execute_GetTargetPoint(Target);
    }

    FVector2D ScreenPos;
    if (!ProjectWorldLocationToScreen(AimPoint, ScreenPos))
    {
        AimTargetWidget->SetVisibility(ESlateVisibility::Hidden);
        return;
    }

    // Optional smoothing
    AimScreenPos = FMath::Vector2DInterpTo(
        AimScreenPos,
        ScreenPos,
        DeltaTime,
        12.f
    );


    AimTargetWidget->SetVisibility(ESlateVisibility::Visible);
    AimTargetWidget->SetPositionInViewport(
        AimScreenPos,
        false
    );
}