#include "TargetCube.h"
#include "HealthComponent.h"
#include "ProjectileBall.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "RadialImpulseBurst.h"
#include "CBGameMode.h"
#include "Cannon.h"

// forward-declare our mode to notify on death
class ACBGameMode;

ATargetCube::ATargetCube()
{
    PrimaryActorTick.bCanEverTick = false;

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh");
    SetRootComponent(Mesh);

    Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Mesh->SetNotifyRigidBodyCollision(true);
    Mesh->OnComponentHit.AddDynamic(this, &ATargetCube::OnHit);

    HealthComp = CreateDefaultSubobject<UHealthComponent>("Health");
    Tags.Add(TEXT("Target"));
}

void ATargetCube::BeginPlay()
{
    Super::BeginPlay();

    if (HealthComp)
    {
        HealthComp->OnZeroHealth.AddDynamic(this, &ATargetCube::OnZeroHealth);
    }
}

void ATargetCube::InitializeBehavior(ETargetStyle InStyle, const FTargetBehavior* InBehavior)
{
    Style = InStyle;
    Behavior = FTargetBehavior();
    if (InBehavior)
    {
        Behavior = *InBehavior;
    }

    ApplyStyleMaterial();
}

void ATargetCube::ApplyStyleMaterial()
{
    // Mesh must exist and be valid
    if (!IsValid(Mesh))
    {
        return;
    }

    // Behavior.StyleMaterial must be a valid material
    if (!IsValid(Behavior.StyleMaterial))
    {
        // Optional: log for debugging
        // UE_LOG(LogTemp, Warning, TEXT("ApplyStyleMaterial: No valid StyleMaterial on %s"), *GetName());
        return;
    }

    // Mesh must have at least one material slot
    if (Mesh->GetNumMaterials() <= 0)
    {
        return;
    }

    Mesh->SetMaterial(0, Behavior.StyleMaterial);
}

void ATargetCube::ResetHealthAndVisuals()
{
    if (HealthComp)
    {
        HealthComp->Health = HealthComp->MaxHealth;
    }
    // Re-apply style material in case something changed during last life
    ApplyStyleMaterial();
}

void ATargetCube::OnHit(UPrimitiveComponent* HitComp, AActor* Other, UPrimitiveComponent* OtherComp,
    FVector NormalImpulse, const FHitResult& Hit)
{
    if (!Other || Other == this) return;

    if (Other->IsA(AProjectileBall::StaticClass()))
    {
        const AProjectileBall* PB = Cast<AProjectileBall>(Other);
        const ACannon* CannonOwner = nullptr;

        if (PB && PB->GetShooter())
        {
            CannonOwner = Cast<ACannon>(PB->GetShooter());
        }
        else
        {
            CannonOwner = Cast<ACannon>(Other->GetOwner());
        }

        // #TODO:
        if (CannonOwner)
        {
            bLastHitByAI = !(CannonOwner->IsPlayerControlled());
            //UE_LOG(LogTemp, Display, TEXT("The player was hit by %d"), static_cast<int32>(bLastHitByAI));
        }

        const float Speed = Other->GetVelocity().Size();
        const float Damage = FMath::GetMappedRangeValueClamped(
            FVector2D(0.f, 2000.f), FVector2D(5.f, 50.f), Speed);

        if (HealthComp)
        {
            HealthComp->ApplyDamage(Damage);
        }

        SpawnImpactEffect(Hit);
    }
}

void ATargetCube::SpawnImpactEffect(const FHitResult& Hit)
{
    if (Style == ETargetStyle::Metal)
    {
        // Optional: Metal spawns decal (if set)
        if (Behavior.ImpactDecal)
        {
            const float S = Behavior.DecalSize;
            UGameplayStatics::SpawnDecalAtLocation(
                this,
                Behavior.ImpactDecal,
                FVector(S, S, S),
                Hit.ImpactPoint,
                Hit.ImpactNormal.Rotation(),
                3.0f);
        }
        // No physics burst for Metal.
    }
    else // Generic style: spawn a one-shot radial impulse
    {
        FTransform Xf(Hit.ImpactNormal.Rotation(), Hit.ImpactPoint, FVector(1.f));
        if (UWorld* W = GetWorld())
        {
            ARadialImpulseBurst* Burst = W->SpawnActorDeferred<ARadialImpulseBurst>(ARadialImpulseBurst::StaticClass(), Xf);
            if (Burst)
            {
                Burst->Init(Behavior.RadialRadius, Behavior.RadialStrength, Behavior.bVelChange, Behavior.bLinearFalloff);
                UGameplayStatics::FinishSpawningActor(Burst, Xf);
            }
        }
    }
}

void ATargetCube::OnZeroHealth()
{
    DieOrRecycle();
}

void ATargetCube::DieOrRecycle()
{
    if (!HealthComp || HealthComp->Health > DestroyHealthThreshold)
        return;

    // Notify GameMode (if exists) that a target died
    // #TODO: 
   ACBGameMode* GM = Cast<ACBGameMode>(GetWorld()->GetAuthGameMode());
   if (!GM) return;
   bLastHitByAI ? GM->NotifyAITargetDestroyed() : GM->NotifyTargetDestroyed();

    OnRecycled.Broadcast(this);
}