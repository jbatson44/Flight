#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GenericTeamAgentInterface.h"
#include "Targetable.h"
#include "CanTarget.h"
#include "HasHealth.h"
#include "WeaponBase.h"
#include "HealthComponent.h"
#include "FlyingShipMovement.h"
#include "FlyingShip.generated.h"

class UStaticMeshComponent;
class USceneComponent;

UCLASS()
class FLIGHT_API AFlyingShip : public APawn, public ITargetable, public IGenericTeamAgentInterface, public ICanTarget, public IHasHealth
{
	GENERATED_BODY()

public:
	AFlyingShip();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// Applies stored flight inputs to movement and rotation once per tick
	virtual void ApplyFlightControl(float DeltaTime);

	// Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* ShipMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UHealthComponent* HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	UFlyingShipMovement* MovementComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
	USceneComponent* TargetAnchor;

	// Flight tuning properties
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float MaxSpeed = 8000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float ForwardSpeedScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float BackwardSpeedScale = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float StrafeSpeedScale = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight")
	float VerticalSpeedScale = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Rotation")
	float PitchTurnRateDegPerSec = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Rotation")
	float YawTurnRateDegPerSec = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Rotation")
	float RollRateDegPerSec = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Banking")
	float AutoBankAngleDeg = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flight|Banking")
	float AutoBankInterpSpeed = 6.0f;

	// Combat & targeting properties
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	TSubclassOf<AWeaponBase> WeaponClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	AWeaponBase* Weapon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Targeting")
	float MaxTargetRange = 20000.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Targeting")
	AActor* CurrentTarget = nullptr;

	// Effects
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	UParticleSystem* ExplosionEffect = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	USoundBase* ExplosionSound = nullptr;

	// Stored flight control state (-1 to +1)
	float ThrottleInput = 0.0f;
	float StrafeInput = 0.0f;
	float VerticalInput = 0.0f;
	float PitchInput = 0.0f;
	float YawInput = 0.0f;
	float RollInput = 0.0f;
	float CurrentAutoBankRoll = 0.0f;

public:
	// Normalized flight input setters (used by PlayerController and AIController)
	UFUNCTION(BlueprintCallable, Category = "Flight|Input")
	void SetThrottleInput(float Value);

	UFUNCTION(BlueprintCallable, Category = "Flight|Input")
	void SetStrafeInput(float Value);

	UFUNCTION(BlueprintCallable, Category = "Flight|Input")
	void SetVerticalInput(float Value);

	UFUNCTION(BlueprintCallable, Category = "Flight|Input")
	void SetPitchInput(float Value);

	UFUNCTION(BlueprintCallable, Category = "Flight|Input")
	void SetYawInput(float Value);

	UFUNCTION(BlueprintCallable, Category = "Flight|Input")
	void SetRollInput(float Value);

	UFUNCTION(BlueprintCallable, Category = "Flight|Input")
	void ClearFlightInputs();

	// Direct thruster & rotation helpers
	virtual void AddThrust(float Value);
	virtual void AddVerticalThrust(float Value);
	virtual void AddStrafe(float Value);
	virtual void AddYaw(float Value);
	virtual void AddPitch(float Value);
	virtual void AddRoll(float Value);

	virtual void StartFire();
	virtual void StopFire();

	UFUNCTION()
	virtual void OnDeath(AActor* DeadActor);

	AWeaponBase* GetWeapon() const { return Weapon; }
	float GetMaxTargetRange() const { return MaxTargetRange; }
	bool GetAimAssistPoint(FVector& OutAimPoint) const;
	virtual void Explode();

	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponEquipped);

	UPROPERTY(BlueprintAssignable)
	FOnWeaponEquipped OnWeaponEquipped;

	// ICanTarget
	virtual AActor* GetCurrentTarget_Implementation() const override;
	virtual void SetCurrentTarget_Implementation(AActor* NewTarget) override;

	// ITargetable
	virtual FText GetTargetName_Implementation() const override;
	virtual FVector GetTargetPoint_Implementation() const override;
	virtual USceneComponent* GetTargetAnchor() const override;

	// IHasHealth
	virtual UHealthComponent* GetHealthComponent_Implementation() const override;

	// IGenericTeamAgentInterface
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Team", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 TeamId = 1;

	virtual FGenericTeamId GetGenericTeamId() const override { return FGenericTeamId(TeamId); }
};