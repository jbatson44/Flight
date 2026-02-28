// Fill out your copyright notice in the Description page of Project Settings.


#include "TurretBase.h"
#include <Kismet/GameplayStatics.h>
#include "TurretAiController.h"
#include "AIController.h"  // For types

// Sets default values
ATurretBase::ATurretBase()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	TurretMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TurretMesh"));
    TurretMesh->SetupAttachment(RootComponent);
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	TargetAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("TargetAnchor"));
	TargetAnchor->SetupAttachment(RootComponent);

    WeaponMount = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponMount"));
    WeaponMount->SetupAttachment(RootComponent);

    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    AIControllerClass = ATurretAIController::StaticClass();
}

// Called when the game starts or when spawned
void ATurretBase::BeginPlay()
{
	Super::BeginPlay();
    AimDotThreshold = FMath::Cos(FMath::DegreesToRadians(AimToleranceDegrees));
	HealthComponent->OnDeath.AddDynamic(this, &ATurretBase::OnDeath);

    if (WeaponClass)
    {
        Weapon = GetWorld()->SpawnActor<AWeaponBase>(WeaponClass);

        if (Weapon)
        {
            Weapon->OwningActor = this;
            Weapon->AttachToComponent(
                WeaponMount,
                FAttachmentTransformRules::SnapToTargetNotIncludingScale
            );
        }
    }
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
void ATurretBase::OnDeath(AActor* DeadActor)
{
    Explode();
    if (Weapon)
    {
        Weapon->Explode();
        Weapon->Destroy();
	}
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

bool ATurretBase::IsAimedAtTarget(AActor* Target) const
{
    if (!Target || !WeaponMount)
        return false;

    FVector ToTarget = (Target->GetActorLocation() - WeaponMount->GetComponentLocation()).GetSafeNormal();
    FVector Forward = WeaponMount->GetForwardVector();

    float Dot = FVector::DotProduct(Forward, ToTarget);
    Dot = FMath::Clamp(Dot, -1.f, 1.f);

    return Dot >= AimDotThreshold;
}

void ATurretBase::RotateToward(AActor* Target, float DeltaTime)
{
    if (!Target || !WeaponMount)
        return;

    FVector ToTarget = Target->GetActorLocation() - WeaponMount->GetComponentLocation();

    FRotator TargetRotation = ToTarget.Rotation();
    FRotator CurrentRotation = WeaponMount->GetComponentRotation();

    FRotator NewRotation = FMath::RInterpTo(
        CurrentRotation,
        TargetRotation,
        DeltaTime,
        YawRotationSpeed
    );

    WeaponMount->SetWorldRotation(NewRotation);
}

AActor* ATurretBase::GetCurrentTarget_Implementation() const
{
    return CurrentTarget;
}

void ATurretBase::SetCurrentTarget_Implementation(AActor* NewTarget)
{
    CurrentTarget = NewTarget;
}

UHealthComponent* ATurretBase::GetHealthComponent_Implementation() const
{
    return HealthComponent;
}