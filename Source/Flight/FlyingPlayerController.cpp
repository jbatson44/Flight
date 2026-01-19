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
}

void AFlyingPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    // Cache pawn reference once input is available
    ControlledShip = Cast<AFlyingPlayerShip>(GetPawn());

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
}

void AFlyingPlayerController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // Cache pawn (in case possession happens after begin play)
    if (!ControlledShip)
    {
        ControlledShip = Cast<AFlyingPlayerShip>(GetPawn());
    }
    UpdateCrosshair(DeltaTime);
    UpdateTargetCandidate();
    UpdateTargetIndicator();
}

void AFlyingPlayerController::MoveForward(float Value)
{
    if (!ControlledShip) ControlledShip = Cast<AFlyingPlayerShip>(GetPawn());
    if (ControlledShip) ControlledShip->SetThrottle(Value);
    //UE_LOG(LogTemp, Warning, TEXT("MoveForward!"));
}

void AFlyingPlayerController::MoveRight(float Value)
{
    if (ControlledShip) ControlledShip->SetStrafe(Value);
    //UE_LOG(LogTemp, Warning, TEXT("MoveRight!"));
}

void AFlyingPlayerController::MoveUp(float Value)
{
    if (ControlledShip) ControlledShip->SetVerticalInput(Value);
    //UE_LOG(LogTemp, Warning, TEXT("MoveRight!"));
}

void AFlyingPlayerController::Pitch(float Value)
{
    if (ControlledShip) ControlledShip->SetPitchInput(Value);
    //UE_LOG(LogTemp, Warning, TEXT("Pitch!"));
}

void AFlyingPlayerController::Yaw(float Value)
{
    if (ControlledShip) ControlledShip->SetYawInput(Value);
    //UE_LOG(LogTemp, Warning, TEXT("Yaw!"));
}

void AFlyingPlayerController::Roll(float Value)
{
    if (ControlledShip) ControlledShip->SetRollInput(Value);
    //UE_LOG(LogTemp, Warning, TEXT("Roll!"));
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
    //if (bHit && HitResult.GetActor()->IsA(AFlyingAiShip::StaticClass()))
    //{
    //    ControlledShip->SetCurrentTarget(HitResult.GetActor());
    //    TargetIndicatorWidget->SetVisibility(ESlateVisibility::Visible);
    //}
    //else
    //{
    //    ControlledShip->SetCurrentTarget(nullptr);
    //    TargetIndicatorWidget->SetVisibility(ESlateVisibility::Hidden);
    //}
    FVector2D TargetScreenPos;
    if (ProjectWorldLocationToScreen(AimWorldPos, TargetScreenPos))
    {
        CrosshairScreenPos = FMath::Vector2DInterpTo(CrosshairScreenPos, TargetScreenPos, DeltaTime, 10.f);

        // Move the widget
        CrosshairWidget->SetPositionInViewport(CrosshairScreenPos, false);
        CrosshairWidget->SetAlignmentInViewport(FVector2D(0.5f, 0.5f));

        // Example reaction
        if (bHit)
        {
            // Change crosshair color / size / animation here
            // Example:
            // CrosshairImage->SetColorAndOpacity(FLinearColor::Red);
        }
        else
        {
            // CrosshairImage->SetColorAndOpacity(FLinearColor::White);
        }

        // Smooth interpolation
        if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(CrosshairImage->Slot))
        {
			// TODO: change crosshair appearance based on hit result
            if (bHit)
            {
                // e.g. red when aiming enemy, yellow on geometry, etc.
                CrosshairImage->SetColorAndOpacity(FLinearColor::Red);
                // or Slot->SetSize(FVector2D(48,48)); bigger
            }
            else
            {
                CrosshairImage->SetColorAndOpacity(FLinearColor::White);
            }
        }
    }
}

void AFlyingPlayerController::UpdateTargetIndicator()
{
    if (!ControlledShip->GetCurrentTarget() || !TargetIndicatorWidget)
        return;

    AActor* TargetActor = ControlledShip->GetCurrentTarget();
    AFlyingAiShip* TargetShip = Cast<AFlyingAiShip>(TargetActor);

    if (!TargetShip)
        return;

    FVector WorldPos = TargetShip->GetTargetPoint();

    // Optional: offset to center / head of ship
    //WorldPos += FVector(0.f, 0.f, 100.f);

    FVector2D ScreenPos;
    if (ProjectWorldLocationToScreen(WorldPos, ScreenPos))
    {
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
        PendingTarget != ControlledShip->GetCurrentTarget())
    {
		ClearTarget();
        ControlledShip->SetCurrentTarget(PendingTarget);

        // Bind to destruction event
        PendingTarget->OnDestroyed.AddDynamic(
            this,
            &AFlyingPlayerController::OnTargetDestroyed
        );

        PendingTarget = nullptr;

        // Switch indicator to "locked" state
        TargetIndicatorWidget->SetVisibility(ESlateVisibility::Visible);

        // Optional: play sound, haptic, etc
    }
}

void AFlyingPlayerController::ClearTarget()
{
    if (!ControlledShip)
        return;

    AActor* CurrentTarget = ControlledShip->GetCurrentTarget();
    if (CurrentTarget)
    {
        CurrentTarget->OnDestroyed.RemoveDynamic(
            this,
            &AFlyingPlayerController::OnTargetDestroyed
        );
    }

    ControlledShip->SetCurrentTarget(nullptr);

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

    for (TActorIterator<AFlyingAiShip> It(GetWorld()); It; ++It)
    {
        AFlyingAiShip* Enemy = *It;
        if (!Enemy)
            continue;

        // World distance check
        float WorldDist = FVector::Distance(
            ControlledShip->GetActorLocation(),
            Enemy->GetActorLocation()
        );

        if (WorldDist > MaxTargetDistance)
            continue;

        FVector2D EnemyScreenPos;
        if (!ProjectWorldLocationToScreen(
            Enemy->GetActorLocation(),
            EnemyScreenPos))
            continue;

        float ScreenDistSq =
            FVector2D::DistSquared(EnemyScreenPos, CrosshairPos);

        if (ScreenDistSq < BestDistSq)
        {
            BestDistSq = ScreenDistSq;
            PendingTarget = Enemy;
        }
    }
}

void AFlyingPlayerController::OnTargetDestroyed(AActor* DestroyedActor)
{
    // Safety check: only react if this is OUR target
    if (ControlledShip && DestroyedActor == ControlledShip->GetCurrentTarget())
    {
        ClearTarget();
    }
}