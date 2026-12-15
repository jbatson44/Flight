// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/Image.h"
#include "PlayerHUDWidget.h"
#include "GameFramework/PlayerController.h"
#include "FlyingPlayerShip.h"
#include "FlyingPlayerController.generated.h"

UCLASS()
class FLIGHT_API AFlyingPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AFlyingPlayerController();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> CrosshairWidgetClass;

	UPROPERTY()
	UUserWidget* CrosshairWidget;

	UPROPERTY()
	UImage* CrosshairImage;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> TargetIndicatorClass;

	UPROPERTY()
	UUserWidget* TargetIndicatorWidget;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> AimTargetClass;

	UPROPERTY()
	UUserWidget* AimTargetWidget;

	UPROPERTY(EditDefaultsOnly, Category = "Targeting")
	float TargetLockRadiusPixels = 500.f;

	UPROPERTY(EditDefaultsOnly, Category = "Targeting")
	float MaxTargetDistance = 100000.f;

	UPROPERTY()
	AActor* PendingTarget;

	// Virtual joystick mouse steering
	UPROPERTY(EditDefaultsOnly, Category = "Flight|Mouse")
	float MouseControlRadius = 400.f;

	UPROPERTY(EditDefaultsOnly, Category = "Flight|Mouse")
	float MouseDeadZone = 15.f;

	UPROPERTY(EditDefaultsOnly, Category = "Flight|Mouse")
	float MouseSensitivity = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "Flight|Mouse")
	float StickResponseExponent = 1.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Flight|Mouse")
	bool bInvertPitch = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AimAssist")
	bool bEnableSoftAimAssist = true;

	// Screen-space radius in pixels around the projected lead indicator
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AimAssist", meta = (ClampMin = "0.0", ClampMax = "400.0"))
	float SoftAimAssistRadiusPixels = 70.f;

	// 0.0 = no bend, 1.0 = full lead point; keep subtle (0.25 - 0.45) for slim ships
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AimAssist", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SoftAimAssistStrength = 0.35f;

	FVector2D VirtualCursorOffset = FVector2D::ZeroVector;

	UFUNCTION()
	void OnTargetDestroyed(AActor* DestroyedActor);

	UFUNCTION()
	void OnPlayerDamaged(
		AActor* DamagedActor,
		float Damage,
		const UDamageType* DamageType,
		AController* InstigatedBy,
		AActor* DamageCauser
	);

	UFUNCTION()
	void OnTargetDamaged(
		AActor* DamagedActor,
		float Damage,
		const UDamageType* DamageType,
		AController* InstigatedBy,
		AActor* DamageCauser
	);

	UFUNCTION()
	void HandleAmmoChanged();

	UFUNCTION()
	void HandleWeaponEquipped();

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> PlayerHUDClass;

	UPROPERTY()
	UPlayerHUDWidget* PlayerHUD;

private:
	void MoveForward(float Value);
	void MoveUp(float Value);
	void MoveRight(float Value);
	void Pitch(float Value);
	void Yaw(float Value);
	void Roll(float Value);
	void OnFirePressed();
	void OnFireReleased();
	void LockTarget();
	void Reload();
	void ClearTarget();
	void UpdateVirtualJoystick(float DeltaTime);
	void UpdateTargetCandidate();
	void UpdateCrosshair(float DeltaTime);
	void UpdateTargetIndicator();
	void UpdatePlayerHealthDisplay();
	void UpdateTargetHealthDisplay();
	void UpdatePlayerAmmoDisplay();
	void UpdateAimIndicator(float DeltaTime);
	FVector ApplySoftAimAssist(const FVector& RawAimWorldPoint, const FVector& LeadWorldPoint, bool bHasValidLead) const;

	UPROPERTY()
	class AFlyingPlayerShip* ControlledShip;

	FVector2D CrosshairScreenPos = FVector2D::ZeroVector;
	FVector2D AimScreenPos = FVector2D::ZeroVector;
};