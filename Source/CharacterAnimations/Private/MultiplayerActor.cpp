// Fill out your copyright notice in the Description page of Project Settings.


#include "MultiplayerActor.h"

AMultiplayerActor::AMultiplayerActor()
{
	PrimaryActorTick.bCanEverTick = true;

	bNetLoadOnClient = true;
	bReplicates = true;
	SetReplicatingMovement(true);

	const bool bAuth = HasAuthority();
	const ENetRole LocalNetRole = GetLocalRole();
}

// Called when the game starts or when spawned
void AMultiplayerActor::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AMultiplayerActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

