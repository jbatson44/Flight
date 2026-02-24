// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CanTarget.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UCanTarget : public UInterface
{
	GENERATED_BODY()
};

/**
 * Pawn that can have a target
 */
class FLIGHT_API ICanTarget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent)
	AActor* GetCurrentTarget() const; 
	UFUNCTION(BlueprintNativeEvent)
	void SetCurrentTarget(AActor* NewTarget);
};
