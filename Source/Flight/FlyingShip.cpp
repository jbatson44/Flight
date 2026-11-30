#include "FlyingShip.h"
#include "GameFramework/Actor.h"
#include "FlyingAiShip.h"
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


    SetCanBeDamaged(true);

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
	CurrentTarget = nullptr;

    TargetAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("TargetAnchor"));
    TargetAnchor->SetupAttachment(RootComponent);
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
			Weapon->OwningActor = this;
            Weapon->AttachToComponent(ShipMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, "MuzzleSocket");
            OnWeaponEquipped.Broadcast();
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

void AFlyingShip::OnDeath(AActor* DeadActor)
{
    Explode();
    if (Weapon)
    {
        Weapon->Explode();
        Weapon->Destroy();
	}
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
bool AFlyingShip::GetAimAssistPoint(FVector& OutAimPoint) const
{
    if (!CurrentTarget || !Weapon)
        return false;

    auto LogFail = [](const TCHAR* Reason)
        {
            if (GEngine)
            {
                GEngine->AddOnScreenDebugMessage(
                    101,
                    0.f,
                    FColor::Red,
                    FString::Printf(TEXT("AimAssist FALSE: %s"), Reason)
                );
            }
        };

    if (!Weapon || !CurrentTarget || !CurrentTarget->Implements<UTargetable>())
    {
        LogFail(TEXT("Null Weapon/Target or missing ITargetable"));
        return false;
    }

    const FVector ShooterPos = Weapon->GetMuzzleWorldLocation();
    const FVector ShooterVelocity = GetVelocity();
    const FVector TargetPos = ITargetable::Execute_GetTargetPoint(CurrentTarget);
    const FVector TargetVelocity = CurrentTarget->GetVelocity();
    const float ProjectileSpeed = Weapon->GetProjectileSpeed();

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            102,
            0.f,
            FColor::Yellow,
            FString::Printf(
                TEXT("Speed=%.0f | TgtVel=%.0f | ShipVel=%.0f"),
                ProjectileSpeed,
                TargetVelocity.Size(),
                ShooterVelocity.Size()
            )
        );
    }

    if (ProjectileSpeed <= KINDA_SMALL_NUMBER)
    {
        LogFail(TEXT("ProjectileSpeed <= 0"));
        return false;
    }

    const FVector D = TargetPos - ShooterPos;
    const FVector RelativeVelocity = TargetVelocity - ShooterVelocity;

    const float a = FVector::DotProduct(RelativeVelocity, RelativeVelocity) - ProjectileSpeed * ProjectileSpeed;
    const float b = 2.f * FVector::DotProduct(D, RelativeVelocity);
    const float c = FVector::DotProduct(D, D);

    constexpr float EPS = 1e-4f;

    // Linear case
    if (FMath::Abs(a) < EPS)
    {
        if (FMath::Abs(b) < EPS)
            return false;

        const float t = -c / b;
        if (t <= 0.f)
            return false;

        OutAimPoint = TargetPos + TargetVelocity * t;
        return true;
    }

    const float Discriminant = b * b - 4.f * a * c;
    if (Discriminant < 0.f)
        return false;

    const float SqrtDisc = FMath::Sqrt(Discriminant);
    const float Denominator = 2.f * a;

    float t1 = (-b - SqrtDisc) / Denominator;
    float t2 = (-b + SqrtDisc) / Denominator;

    float t = TNumericLimits<float>::Max();
    if (t1 > 0.f) t = t1;
    if (t2 > 0.f && t2 < t) t = t2;

    if (t == TNumericLimits<float>::Max())
        return false;

    constexpr float MaxLeadTime = 5.f;
    t = FMath::Clamp(t, 0.f, MaxLeadTime);

    if (t <= 0.f || !FMath::IsFinite(t))
    {
        LogFail(TEXT("Invalid or non-positive t"));
        return false;
    }

    OutAimPoint = TargetPos + TargetVelocity * t;
    DrawDebugSphere(GetWorld(), OutAimPoint, 60.f, 12, FColor::Cyan, false, -1.f, 0, 3.f);
    DrawDebugLine(GetWorld(), ShooterPos, OutAimPoint, FColor::Green, false, -1.f, 0, 2.f);

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            103,
            0.f,
            FColor::Cyan,
            FString::Printf(TEXT("AimAssist TRUE | t=%.3fs | LeadOffset=%.0f"), t, (OutAimPoint - TargetPos).Size())
        );
    }

    return true;
}

FVector AFlyingShip::GetTargetPoint_Implementation() const
{
    return TargetAnchor->GetComponentLocation();
}

USceneComponent* AFlyingShip::GetTargetAnchor() const
{
    return TargetAnchor;
}

AActor* AFlyingShip::GetCurrentTarget_Implementation() const
{
    return CurrentTarget;
}

void AFlyingShip::SetCurrentTarget_Implementation(AActor* NewTarget)
{
    CurrentTarget = NewTarget;
}

UHealthComponent* AFlyingShip::GetHealthComponent_Implementation() const
{
    return HealthComponent;
}