// Fill out your copyright notice in the Description page of Project Settings.


#include "FlyingAiShip.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "FlyingPlayerShip.h"

AFlyingAiShip::AFlyingAiShip()
{
    PrimaryActorTick.bCanEverTick = true;

    // Add movement
    MovementComp = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("MovementComp"));
    MovementComp->UpdatedComponent = RootComponent;
    MovementComp->MaxSpeed = MaxSpeed;

    // Vision sphere
    //VisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("VisionSphere"));
    //VisionSphere->SetupAttachment(RootComponent);
    //VisionSphere->SetSphereRadius(1000.0f); // detection radius
    //VisionSphere->SetCollisionProfileName(TEXT("Trigger"));

    //VisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AFlyingAiShip::OnSeeActor);
    //VisionSphere->OnComponentEndOverlap.AddDynamic(this, &AFlyingAiShip::OnLoseActor);

    TargetAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("TargetAnchor"));
    TargetAnchor->SetupAttachment(RootComponent);
    TargetAnchor->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
}

void AFlyingAiShip::BeginPlay()
{
    Super::BeginPlay();
}

void AFlyingAiShip::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (TargetActor)
    {
        MoveTowardsTarget(DeltaTime);
    }
}

void AFlyingAiShip::MoveTowardsTarget(float DeltaTime)
{
    FVector Dir = (TargetActor->GetActorLocation() - GetActorLocation()).GetSafeNormal();
    FRotator DesiredRot = Dir.Rotation();
    FRotator NewRot = FMath::RInterpTo(GetActorRotation(), DesiredRot, DeltaTime, TurnRate);
    SetActorRotation(NewRot);

    MovementComp->AddInputVector(GetActorForwardVector()); // speed is controlled by MaxSpeed
}

//void AFlyingAiShip::OnSeeActor(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
//    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
//{
//    if (GEngine)
//    {
//        GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, TEXT("OnSeeActor!"));
//    }
//    if (OtherActor && OtherActor->ActorHasTag("PlayerShip")) // tag your player
//    {
//        AFlyingPlayerShip* PlayerShip = Cast<AFlyingPlayerShip>(OtherActor);
//        if (PlayerShip) 
//        {
//            TargetActor = PlayerShip;
//            if (GEngine)
//            {
//                GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, TEXT("Player spotted!"));
//            }
//        }
//    }
//}
//
//void AFlyingAiShip::OnLoseActor(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
//    UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
//{
//    if (GEngine)
//    {
//        GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, TEXT("OnLoseActor!"));
//    }
//    if (OtherActor == TargetActor)
//    {
//        TargetActor = nullptr;
//        if (GEngine)
//        {
//            GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, TEXT("Player left!"));
//        }
//    }
//}

FText AFlyingAiShip::GetTargetName_Implementation() const
{
    return FText::FromString(TEXT("Flying AI Ship"));
}

FVector AFlyingAiShip::GetTargetPoint_Implementation() const
{
    return TargetAnchor->GetComponentLocation();
}