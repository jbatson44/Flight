// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "TurretAiController.generated.h"

/**
 * 
 */
UCLASS()
class FLIGHT_API ATurretAIController : public AAIController
{
	GENERATED_BODY()
	
protected:
public:
	virtual void Tick(float DeltaTime) override;
	ATurretAIController();
	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	void SetTarget(AActor* Target);
	void ClearTarget();
	UFUNCTION()
	void OnTargetDeath(AActor* DeadActor);
};
