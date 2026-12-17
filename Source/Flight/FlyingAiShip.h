// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "FlyingShip.h"
#include <Components/SphereComponent.h>
#include "FlyingAiShip.generated.h"


UCLASS()
class FLIGHT_API AFlyingAiShip : public AFlyingShip
{
    GENERATED_BODY()

public:
    AFlyingAiShip();
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    USphereComponent* VisionSphere;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float AttackRange = 1500.f;

    virtual FText GetTargetName_Implementation() const override;

protected:
    virtual void BeginPlay() override;

private:
};