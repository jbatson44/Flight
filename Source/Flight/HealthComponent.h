#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Delegates/DelegateCombinations.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeathSignature, AActor*, DeadActor);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class FLIGHT_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UHealthComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

private:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Health", meta = (AllowPrivateAccess = "true"))
    float MaxHealth = 100.f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health", meta = (AllowPrivateAccess = "true"))
    float CurrentHealth;

public:
    UFUNCTION()
    void HandleTakeAnyDamage(AActor* DamagedActor, float DamageAmount,
        const UDamageType* DamageType,
        AController* InstigatedBy, AActor* DamageCauser);
    void ApplyDamage(float DamageAmount, AActor* DamageCauser);


    /** Expose for UI or other systems */
    UFUNCTION(BlueprintPure, Category = "Health")
    float GetHealth() const { return CurrentHealth; }


    float GetHealthPercentage() const { return CurrentHealth / MaxHealth; }

    UPROPERTY(BlueprintAssignable)
    FOnDeathSignature OnDeath;
};
