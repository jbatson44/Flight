// Fill out your copyright notice in the Description page of Project Settings.

#include "FlyingPlayerController.h"
#include "Blueprint/UserWidget.h"
#include <Blueprint/WidgetLayoutLibrary.h>
#include "Components/CanvasPanelSlot.h"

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
    InputComponent->BindAction("Fire", IE_Pressed, this, &AFlyingPlayerController::OnFire);
    InputComponent->BindAction("Target", IE_Pressed, this, &AFlyingPlayerController::OnTarget);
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

void AFlyingPlayerController::OnFire()
{
    if (ControlledShip)
    {
        ControlledShip->Fire();
    }
}

void AFlyingPlayerController::OnTarget()
{
    if (ControlledShip)
    {
        ControlledShip->AcquireTarget();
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

    // Debug line
    DrawDebugLine(
        World,
        Start,
        AimWorldPos,
        bHit ? FColor::Green : FColor::Red,
        false,
        0.f,
        0,
        2.f
    );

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

        // Debug print
        if (GEngine)
        {
            FVector2D ScreenPos = TargetScreenPos;
            GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Red, FString::Printf(TEXT("X")));
            int32 ViewportX, ViewportY;
            GetViewportSize(ViewportX, ViewportY); // fills integers

            FVector2D ViewportSize((float)ViewportX, (float)ViewportY); // convert to float if needed

            FString DebugText = FString::Printf(
                TEXT("CrosshairWidget Pos: (%.1f, %.1f)  TargetScreenPos: (%.1f, %.1f)  Viewport Max: (%.1f, %.1f)"),
                CrosshairScreenPos.X, CrosshairScreenPos.Y,
                TargetScreenPos.X, TargetScreenPos.Y,
                ViewportSize.X, ViewportSize.Y
            );
            GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Yellow, DebugText);
        }
        // Smooth interpolation
        if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(CrosshairImage->Slot))
        {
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
            //FVector2D CurrentPos = CanvasSlot->GetPosition();
            //FVector2D NewPos = FMath::Vector2DInterpTo(CurrentPos, TargetScreenPos - CanvasSlot->GetSize() / 2, DeltaTime, 10.f);
            //CanvasSlot->SetPosition(NewPos);

            //// Debug
            //if (GEngine)
            //{
            //    FString DebugText = FString::Printf(
            //        TEXT("Crosshair Pos: (%.1f, %.1f)  Target Pos: (%.1f, %.1f)"),
            //        NewPos.X, NewPos.Y,
            //        TargetScreenPos.X, TargetScreenPos.Y
            //    );
            //    GEngine->AddOnScreenDebugMessage(-1, 0.f, FColor::Green, DebugText);
            //}
        }
    }
}
