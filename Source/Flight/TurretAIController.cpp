// Fill out your copyright notice in the Description page of Project Settings.

#include "TurretAiController.h"
#include "TurretBase.h"

ATurretAIController::ATurretAIController()
{
    PrimaryActorTick.bCanEverTick = true;

    // Use inherited PerceptionComponent
    if (!PerceptionComponent)
    {
        PerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("PerceptionComponent"));
    }

    UAISenseConfig_Sight* SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));

    SightConfig->SightRadius = 5000.f;
    SightConfig->LoseSightRadius = 5500.f;
    SightConfig->PeripheralVisionAngleDegrees = 90.f;
    SightConfig->SetMaxAge(2.0f);

    SightConfig->DetectionByAffiliation.bDetectEnemies = true;
    SightConfig->DetectionByAffiliation.bDetectNeutrals = false;
    SightConfig->DetectionByAffiliation.bDetectFriendlies = false;

    PerceptionComponent->ConfigureSense(*SightConfig);
    PerceptionComponent->SetDominantSense(SightConfig->GetSenseImplementation());

    PerceptionComponent->OnTargetPerceptionUpdated.AddDynamic(
        this,
        &ATurretAIController::OnTargetPerceptionUpdated
    );
}
void ATurretAIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
    ATurretBase* Turret = Cast<ATurretBase>(GetPawn());
    if (!Turret)
        return;

	// Only consider actors that implement the team interface
    if (!Actor || !Actor->Implements<UGenericTeamAgentInterface>())
        return;

    IGenericTeamAgentInterface* TargetTeamAgent = Cast<IGenericTeamAgentInterface>(Actor);
    if (!TargetTeamAgent)
        return;

    // Only target enemies
	bool isEnemy = TargetTeamAgent->GetGenericTeamId() != Turret->GetGenericTeamId();
    if (Stimulus.WasSuccessfullySensed() && isEnemy)
    {
        ICanTarget::Execute_SetCurrentTarget(Turret, Actor);
    }
    else if (Actor == ICanTarget::Execute_GetCurrentTarget(Turret))
    {
        ICanTarget::Execute_SetCurrentTarget(Turret, nullptr);
        Turret->GetWeapon()->StopFire();
    }
}

void ATurretAIController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    ATurretBase* Turret = Cast<ATurretBase>(GetPawn());
    if (!Turret)
        return;
    AActor* target = ICanTarget::Execute_GetCurrentTarget(Turret);
    if (target)
    {
        Turret->RotateToward(target, DeltaTime);

        if (Turret->IsAimedAtTarget(target))
        {

            UE_LOG(LogTemp, Warning, TEXT("IsAimedAtTarget firing"));
            if (!Turret->GetWeapon()->GetIsFiring())
            {
                Turret->GetWeapon()->StartFire();
            }
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("not IsAimedAtTarget"));
            Turret->GetWeapon()->StopFire();
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("no target"));
        Turret->GetWeapon()->StopFire();
    }
}