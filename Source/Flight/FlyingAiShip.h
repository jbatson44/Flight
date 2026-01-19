// Fill out your copyright notice in the Description page of Project Settings.

#pragma once


#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "FlyingShip.h"
#include "FlyingAiShip.generated.h"


UCLASS()
class FLIGHT_API AFlyingAiShip : public AFlyingShip
{
    GENERATED_BODY()

public:
    AFlyingAiShip();
    virtual void Tick(float DeltaTime) override;
    FVector GetTargetPoint() const;
	void SetIsUserTarget(bool bIsUserTarget) { IsUserTarget = bIsUserTarget; }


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

protected:
    virtual void BeginPlay() override;

private:
    void MoveTowardsTarget(float DeltaTime);
    bool IsUserTarget;
  /*  void OnSeeActor(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
    void OnLoseActor(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);*/
};