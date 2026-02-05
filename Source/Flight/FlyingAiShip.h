// Fill out your copyright notice in the Description page of Project Settings.

#pragma once


#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "FlyingShip.h"
#include "Targetable.h"
#include "FlyingAiShip.generated.h"


UCLASS()
class FLIGHT_API AFlyingAiShip : public AFlyingShip, public ITargetable
{
    GENERATED_BODY()

public:
    AFlyingAiShip();
    virtual void Tick(float DeltaTime) override;


    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UFloatingPawnMovement* MovementComp;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    USphereComponent* VisionSphere;

    // Variables
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    AActor* TargetActor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float AttackRange = 1500.f;

    UPROPERTY(VisibleAnywhere)
    USceneComponent* TargetAnchor;

    virtual FText GetTargetName_Implementation() const override;
    virtual FVector GetTargetPoint_Implementation() const override;

protected:
    virtual void BeginPlay() override;

private:
    void MoveTowardsTarget(float DeltaTime);
};