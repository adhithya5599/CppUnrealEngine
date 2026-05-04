// Fill out your copyright notice in the Description page of Project Settings.


#include "RadialImpulseBurst.h"
#include <PhysicsEngine/RadialForceComponent.h>

// Sets default values
ARadialImpulseBurst::ARadialImpulseBurst()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Radial = CreateDefaultSubobject<URadialForceComponent>(TEXT("Radial"));
	Radial->SetupAttachment(Root);
	Radial->Radius = RadiusField;
	Radial->ImpulseStrength = ImpulseStrength;
	Radial->bImpulseVelChange = bVelocityChange;
	Radial->bIgnoreOwningActor = true;

	Radial->AddCollisionChannelToAffect(ECC_WorldDynamic);
	Radial->AddCollisionChannelToAffect(ECC_PhysicsBody);

	AActor::InitialLifeSpan = 5.f;
}

void ARadialImpulseBurst::Init(float InRadius, float InStrength, bool bInVelChange, bool bInLinearFalloff)
{
	this->RadiusField = InRadius;
	this->ImpulseStrength = InStrength;
	this->bVelocityChange = bInVelChange;

	if (Radial)
	{
		Radial->Radius = this->RadiusField;
		Radial->ImpulseStrength = this->ImpulseStrength;
		Radial->bImpulseVelChange = this->bVelocityChange;

		Radial->Falloff = bInLinearFalloff ? ERadialImpulseFalloff::RIF_Linear : ERadialImpulseFalloff::RIF_Constant;
	}
}

// Called when the game starts or when spawned
void ARadialImpulseBurst::BeginPlay()
{
	Super::BeginPlay();
	if (Radial)
	{
		Radial->FireImpulse();
	}
}

// Called every frame
void ARadialImpulseBurst::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

