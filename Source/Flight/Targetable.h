// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Targetable.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UTargetable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Pawn that can be targeted by other pawns
 */
class FLIGHT_API ITargetable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Target")
	FVector GetTargetPoint() const;
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Target")
	FText GetTargetName() const;
	virtual USceneComponent* GetTargetAnchor() const = 0;
};
