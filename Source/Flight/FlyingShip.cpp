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
    if (HasValidTarget())
    {
        // Implement any behavior when a valid target is present
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Current Target: %s (%s)"),
            *CurrentTarget->GetName(),
            *CurrentTarget->GetClass()->GetName()
        );
	}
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

void AFlyingShip::StartFire()
{
    if (Weapon)
    {
        Weapon->StartFire();
    }
}

void AFlyingShip::StopFire()
{
    if (Weapon)
    {
        Weapon->StopFire();
    }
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

AActor* AFlyingShip::AcquireTarget()
{
    FVector Start = GetActorLocation();
    FVector End = Start + GetActorForwardVector() * MaxTargetRange;

    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);

    bool bHit = UKismetSystemLibrary::LineTraceSingle(
        GetWorld(),
        Start,
        End,
        UEngineTypes::ConvertToTraceType(ECC_Pawn),
        false,
        TArray<AActor*>({ this }),
        EDrawDebugTrace::ForDuration,
        Hit,
        true
    );
    if (bHit && Hit.GetActor())
    {
        CurrentTarget = Hit.GetActor();
    }
    else
    {
        CurrentTarget = nullptr;
    }

    return CurrentTarget;
}

bool AFlyingShip::HasValidTarget() const
{
    return IsValid(CurrentTarget);
}