#include "RadialImpulseBurst.h"
#include "PhysicsEngine/RadialForceComponent.h"

ARadialImpulseBurst::ARadialImpulseBurst()
{
    PrimaryActorTick.bCanEverTick = false;

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    Radial = CreateDefaultSubobject<URadialForceComponent>(TEXT("Radial"));
    Radial->SetupAttachment(Root);

    // Reasonable defaults; we’ll override with Init
    Radial->Radius = Radius;
    Radial->ImpulseStrength = Strength;
    Radial->bImpulseVelChange = bVelChange;
    Radial->bIgnoreOwningActor = true;

    // Affect dynamic/physics bodies by default
    Radial->AddCollisionChannelToAffect(ECC_WorldDynamic);
    Radial->AddCollisionChannelToAffect(ECC_PhysicsBody);

    // We’re using FireImpulse() so AutoActivate doesn’t matter.
    Radial->bAutoActivate = false;

    // Tiny lifespan so we clean up
    InitialLifeSpan = 0.2f;
}

void ARadialImpulseBurst::Init(float InRadius, float InStrength, bool bInVelChange, bool bInLinearFalloff)
{
    Radius = InRadius;
    Strength = InStrength;
    bVelChange = bInVelChange;
    bLinearFalloff = bInLinearFalloff;

    if (Radial)
    {
        Radial->Radius = Radius;
        Radial->ImpulseStrength = Strength;
        Radial->bImpulseVelChange = bVelChange;
        Radial->Falloff = bLinearFalloff ? RIF_Linear : RIF_Constant;
    }
}

void ARadialImpulseBurst::BeginPlay()
{
    Super::BeginPlay();

    if (Radial)
    {
        Radial->FireImpulse();
    }
}