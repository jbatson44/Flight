// Fill out your copyright notice in the Description page of Project Settings.


#include "FlyingShipMovement.h"
#include "Engine/Engine.h" // For GEngine
#include "GameFramework/Actor.h"

UFlyingShipMovement::UFlyingShipMovement()
{
}

float UFlyingShipMovement::GetMaxSpeed() const
{
    return Super::GetMaxSpeed(); 
}