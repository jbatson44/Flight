// Fill out your copyright notice in the Description page of Project Settings.


#include "TurretBase.h"
#include <Kismet/GameplayStatics.h>

// Sets default values
ATurretBase::ATurretBase()
{
	TurretMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TurretMesh"));
	RootComponent = TurretMesh;
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	TargetAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("TargetAnchor"));
	TargetAnchor->SetupAttachment(RootComponent);
}

// Called when the game starts or when spawned
void ATurretBase::BeginPlay()
{
	Super::BeginPlay();
	HealthComponent->OnDeath.AddDynamic(this, &ATurretBase::OnDeath);
	
}

// Called every frame
void ATurretBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

FText ATurretBase::GetTargetName_Implementation() const
{
	return FText::FromString(TEXT("Turret Base"));
}

FVector ATurretBase::GetTargetPoint_Implementation() const
{
	return TargetAnchor->GetComponentLocation();
}

USceneComponent* ATurretBase::GetTargetAnchor() const
{
	return TargetAnchor;
}
void ATurretBase::OnDeath()
{
    Explode();
    Destroy();
}


void ATurretBase::Explode()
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