#include "FlyingShip.h"
#include "GameFramework/Actor.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Engine/World.h"
#include <string>
#include "WeaponBase.h"
#include <Kismet/GameplayStatics.h>

// Sets default values
AFlyingShip::AFlyingShip()
{
    PrimaryActorTick.bStartWithTickEnabled = true;
    SetActorTickEnabled(true);
    PrimaryActorTick.bCanEverTick = true;


    SetCanBeDamaged(true); // <-- Add this

    // Create mesh and set as root
    ShipMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShipMesh"));
    RootComponent = ShipMesh;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(TEXT("/Engine/BasicShapes/Cone.Cone"));
    if (MeshAsset.Succeeded())
    {
        ShipMesh->SetStaticMesh(MeshAsset.Object);
        ShipMesh->SetRelativeScale3D(FVector(1.0f));
    }

    MovementComponent = CreateDefaultSubobject<UFlyingShipMovement>(TEXT("MovementComponent"));
    MovementComponent->UpdatedComponent = RootComponent;
	MovementComponent->MaxSpeed = MaxSpeed;

	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));

}

// Called when the game starts or when spawned
void AFlyingShip::BeginPlay()
{
    Super::BeginPlay();
    HealthComponent->OnDeath.AddDynamic(this, &AFlyingShip::OnDeath);

    if (WeaponClass)
    {
        FActorSpawnParameters Params;
        Params.Owner = this;

        Weapon = GetWorld()->SpawnActor<AWeaponBase>(WeaponClass, Params);

        if (Weapon)
        {
			Weapon->OwnerShip = this;
            Weapon->AttachToComponent(ShipMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, "MuzzleSocket");
        }
    }
}

void AFlyingShip::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void AFlyingShip::AddThrust(float Value)
{
    if (!MovementComponent) return;

    MovementComponent->ForwardInput = Value;

    const bool bIsStrafing = FMath::Abs(MovementComponent->StrafeInput) > KINDA_SMALL_NUMBER;
    const bool bIsAscending = FMath::Abs(MovementComponent->VerticalInput) > KINDA_SMALL_NUMBER;

    float SpeedScale = ForwardSpeedScale;
    if (Value < 0.f)
        SpeedScale = BackwardSpeedScale; 

    if (FMath::Abs(Value) > KINDA_SMALL_NUMBER)
    {
        AddMovementInput(GetActorForwardVector(), Value * SpeedScale);
    }
}

void AFlyingShip::AddVerticalThrust(float Value)
{
    if (MovementComponent)
    {
        MovementComponent->VerticalInput = Value;
    }
    if (FMath::Abs(Value) > KINDA_SMALL_NUMBER)
    {
        AddMovementInput(GetActorUpVector(), Value * VerticalSpeedScale);
    }
}

void AFlyingShip::AddStrafe(float Value)
{
    if (MovementComponent) 
    {
        MovementComponent->StrafeInput = Value;
    }
    if (FMath::Abs(Value) > KINDA_SMALL_NUMBER)
    {
        AddMovementInput(GetActorRightVector(), Value * StrafeSpeedScale);
    }
}

void AFlyingShip::AddYaw(float Value)
{
    AddActorLocalRotation(FRotator(0.f, Value * YawRate * GetWorld()->GetDeltaSeconds(), 0.f));
}

void AFlyingShip::AddPitch(float Value)
{
    AddActorLocalRotation(FRotator(Value * TurnRate * GetWorld()->GetDeltaSeconds(), 0.f, 0.f));
}

void AFlyingShip::AddRoll(float Value)
{
    AddActorLocalRotation(FRotator(0.f, 0.f, Value * RollRate * GetWorld()->GetDeltaSeconds()));
}

void AFlyingShip::Fire()
{
    if (Weapon)
    {
		Weapon->Fire();
    }
  //  if (ProjectileClass)
  //  {
  //      FVector ForwardOffset = ShipMesh->GetForwardVector() * 200.f; // 50 units ahead
  //      FVector MuzzlePos = ShipMesh->GetSocketLocation(TEXT("MuzzleSocket")) + ForwardOffset;
  //      //FVector MuzzlePos = ShipMesh->GetSocketLocation(TEXT("MuzzleSocket"));
  //      FRotator SpawnRotation = ShipMesh->GetSocketRotation(TEXT("MuzzleSocket"));
  //      
  //      FActorSpawnParameters SpawnParams;
  //      SpawnParams.Owner = this;
  //      SpawnParams.Instigator = GetInstigator();

  //      AShipProjectile* projectile = GetWorld()->SpawnActor<AShipProjectile>(ProjectileClass, MuzzlePos, SpawnRotation, SpawnParams);

  //      if (projectile && projectile->ProjectileMovement)
  //      {
  //          // Compute base forward velocity
  //          FVector forwardvector = GetActorForwardVector();
  //          float basespeed = projectile->ProjectileMovement->InitialSpeed;

  //          // start moving in ship's facing direction
  //          projectile->ProjectileMovement->Velocity = forwardvector * basespeed;

  //          // add ship’s current velocity (inherit momentum)
  //          projectile->ProjectileMovement->Velocity += GetVelocity();
		//}

  //  }
}

void AFlyingShip::OnDeath()
{
    Explode();
	Destroy();
}


void AFlyingShip::Explode()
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