// Fill out your copyright notice in the Description page of Project Settings.


#include "HealthComponent.h"

// Sets default values for this component's properties
UHealthComponent::UHealthComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

    CurrentHealth = MaxHealth;

	// ...
}


void UHealthComponent::BeginPlay()
{
    Super::BeginPlay();

    AActor* Owner = GetOwner();
    if (Owner)
    {
        Owner->OnTakeAnyDamage.AddDynamic(this, &UHealthComponent::HandleTakeAnyDamage);
    }
}

void UHealthComponent::HandleTakeAnyDamage(AActor* DamagedActor, float DamageAmount,
    const UDamageType* DamageType,
    AController* InstigatedBy, AActor* DamageCauser)
{
    ApplyDamage(DamageAmount, DamageCauser);
}

void UHealthComponent::ApplyDamage(float DamageAmount, AActor* DamageCauser)
{
    if (DamageAmount <= 0.f || CurrentHealth <= 0.f)
    {
        return;
    }
	CurrentHealth -= DamageAmount;

    AActor* Owner = GetOwner();
    // died so trigger event
    if (CurrentHealth <= 0.f)
    {
        OnDeath.Broadcast(Owner);
    }
}
