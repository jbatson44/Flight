// Fill out your copyright notice in the Description page of Project Settings.


#include "ShipProjectile.h"
#include "FlyingShip.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"

// Sets default values
AShipProjectile::AShipProjectile()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
    
    CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComp")); CollisionComp->InitSphereRadius(10.f);
    CollisionComp->BodyInstance.bUseCCD = true;
    CollisionComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    CollisionComp->SetCollisionObjectType(ECC_WorldDynamic);
    CollisionComp->SetCollisionResponseToAllChannels(ECR_Block);
    CollisionComp->SetNotifyRigidBodyCollision(true);
    RootComponent = CollisionComp;
    CollisionComp->OnComponentHit.AddDynamic(this, &AShipProjectile::OnHit);
    CollisionComp->SetHiddenInGame(false);
    CollisionComp->SetVisibility(true); 
    CollisionComp->SetGenerateOverlapEvents(true);

    ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
    ProjectileMesh->SetupAttachment(CollisionComp);
    ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); 
    ProjectileMesh->SetRelativeLocation(FVector::ZeroVector);


    static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (MeshAsset.Succeeded())
    {
        ProjectileMesh->SetStaticMesh(MeshAsset.Object);
        ProjectileMesh->SetRelativeScale3D(FVector(1.0f));
    }

    ProjectileMesh->SetSimulatePhysics(false);

    // Movement
    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
    ProjectileMovement->SetUpdatedComponent(CollisionComp);
    ProjectileMovement->InitialSpeed = 13000.f;
    ProjectileMovement->MaxSpeed = 13000.f;
    ProjectileMovement->bRotationFollowsVelocity = true;
    ProjectileMovement->ProjectileGravityScale = 0.f; 
    ProjectileMovement->bAutoActivate = false;
    ProjectileMovement->bSweepCollision = true;
}

// Called when the game starts or when spawned
void AShipProjectile::BeginPlay()
{
	Super::BeginPlay(); 
    if (AActor* MyOwner = GetOwner())
    {
        CollisionComp->IgnoreActorWhenMoving(MyOwner, true);
    }
    SetLifeSpan(LifeTime); 
}

// Called every frame
void AShipProjectile::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void AShipProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{

    if (OtherActor && OtherActor != this && OtherComp && OtherActor != OwningActor)
    {
        UE_LOG(LogTemp, Warning, TEXT("hit something"));
        // Apply damage
        UGameplayStatics::ApplyDamage(OtherActor, Damage, GetInstigatorController(), this, UDamageType::StaticClass());
        Explode();
        Destroy();
    }
}

void AShipProjectile::Explode()
{
    // Spawn a particle effect at the projectile’s location
    if (ExplosionEffect)
    {
        UParticleSystemComponent* PSC =
            UGameplayStatics::SpawnEmitterAtLocation(
                GetWorld(),
                ExplosionEffect,
                GetActorLocation(),
                GetActorRotation(),
                true
            );

        if (PSC)
        {
            PSC->SetWorldScale3D(FVector(ExplosionScale));
        }
    }

    // Play explosion sound
    if (ExplosionSound)
    {
        UGameplayStatics::PlaySoundAtLocation(
            this,
            ExplosionSound,
            GetActorLocation(),
            ExplosionSoundVolume
        );
    }
}

void AShipProjectile::InitProjectile(AActor* owningActor, FVector weaponForwardVector)
{
    OwningActor = owningActor;
    SetOwner(owningActor);

    if (OwningActor)
    {
        CollisionComp->IgnoreActorWhenMoving(OwningActor, true);
    }

    if (ProjectileMovement)
    {
        const float LaunchSpeed = ProjectileSpeed > 0.f ? ProjectileSpeed : ProjectileMovement->MaxSpeed;
        ProjectileMovement->InitialSpeed = LaunchSpeed;
        ProjectileMovement->MaxSpeed = LaunchSpeed;

        FVector FinalVelocity = weaponForwardVector.GetSafeNormal() * LaunchSpeed;
        if (OwningActor)
        {
            FinalVelocity += OwningActor->GetVelocity();
        }

        // Allow inherited velocity to push speed above base LaunchSpeed if needed,
        // or keep MaxSpeed >= FinalVelocity.Size() so velocity isn't unexpectedly clipped.
        if (FinalVelocity.Size() > ProjectileMovement->MaxSpeed)
        {
            ProjectileMovement->MaxSpeed = FinalVelocity.Size();
        }

        ProjectileMovement->Velocity = FinalVelocity;
        ProjectileMovement->Activate(true);
    }
}