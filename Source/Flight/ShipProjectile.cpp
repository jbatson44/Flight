// Fill out your copyright notice in the Description page of Project Settings.


#include "ShipProjectile.h"
#include "FlyingShip.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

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

    DrawDebugSphere(
        GetWorld(),
        CollisionComp->GetComponentLocation(),
        CollisionComp->GetScaledSphereRadius(),
        12,
        FColor::Red,
        false,
        -1.f, // draw for 1 frame only
        0,
        1.f
    );
}

void AShipProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
    UE_LOG(LogTemp, Warning, TEXT("in projectile onhit"));

    if (OtherActor && OtherActor != this && OtherComp && OtherActor != OwnerShip)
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
        UGameplayStatics::SpawnEmitterAtLocation(
            GetWorld(),
            ExplosionEffect,
            GetActorLocation(),
            GetActorRotation(),
            true
        );
    }

    // Play explosion sound
    if (ExplosionSound)
    {
        UGameplayStatics::PlaySoundAtLocation(
            this,
            ExplosionSound,
            GetActorLocation()
        );
    }
}

void AShipProjectile::InitProjectile(AFlyingShip* ownerShip, FVector weaponForwardVector)
{
    OwnerShip = ownerShip;
    if (ProjectileMovement)
    {
        //ProjectileMovement->InitialSpeed = ProjectileSpeed;
        //ProjectileMovement->MaxSpeed = ProjectileSpeed;

        // start moving in ship's facing direction
        ProjectileMovement->Velocity = weaponForwardVector * ProjectileMovement->MaxSpeed;

        // add ship’s current velocity (inherit momentum)
        if (OwnerShip)
        {
            FVector shipVelocity = OwnerShip->GetVelocity();
            ProjectileMovement->Velocity += shipVelocity;
        }
        ProjectileMovement->Activate(true);
    }
}