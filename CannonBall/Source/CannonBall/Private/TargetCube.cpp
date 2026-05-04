#include "TargetCube.h"
#include "HealthComponent.h"
#include "ProjectileBall.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "RadialImpulseBurst.h"
#include "CBGameMode.h"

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

// #TODO: uncomment after including TargetTypes.h in the header
void ATargetCube::InitializeBehavior(ETargetStyle InStyle, const FTargetBehavior* InBehavior)
{
    // #TODO:
    Style = InStyle;
    if (InBehavior)
    {
        Behavior = *InBehavior;
    }
    ApplyStyleMaterial();
}

void ATargetCube::ApplyStyleMaterial()
{
    //Mesh must exist and be valid
    if (!IsValid(Mesh))
    {
        return;
    }

    // #TODO: uncomment after defining Behavior in TargetCube.h
    // Behavior.StyleMaterial must be a valid material
    if (!IsValid(Behavior.StyleMaterial))
    {
        // Optional: log for debugging
        UE_LOG(LogTemp, Warning, TEXT("ApplyStyleMaterial: No valid StyleMaterial on %s"), *GetName());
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
    // #TODO: uncomment after defining these in TargetCube.h
    if (Style == ETargetStyle::Metal)
    {
        // Optional: Metal spawns decal (if set)
        if (Behavior.ImpactDecal)
        {
            // #TODO:
            const float DecalLifeSpan = 3.f;
            UGameplayStatics::SpawnDecalAtLocation(GetWorld(), Behavior.ImpactDecal,FVector(Behavior.DecalSize, Behavior.DecalSize, Behavior.DecalSize),
                Hit.ImpactPoint, Hit.ImpactNormal.Rotation(), DecalLifeSpan);
        }
        // No physics burst for Metal.
    }
    else // Generic style: spawn a one-shot radial impulse
    {
        FTransform Xf(Hit.ImpactNormal.Rotation(), Hit.ImpactPoint, FVector(1.f));
        if (UWorld* W = GetWorld())
        {
            // #TODO:
            ARadialImpulseBurst* Radial = W->SpawnActorDeferred<ARadialImpulseBurst>(ARadialImpulseBurst::StaticClass(), Xf);            
            Radial->Init(Behavior.RadialRadius, Behavior.RadialStrength, Behavior.bVelChange, Behavior.bLinerFalloff);
            UGameplayStatics::FinishSpawningActor(Radial, Xf);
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
    if (UWorld* W = GetWorld())
    {
        if (AGameModeBase* GM = W->GetAuthGameMode())
        {
            // Cast to our custom mode if available
            if (ACBGameMode* CBGM = Cast<ACBGameMode>(GM))
            {
                CBGM->NotifyTargetDestroyed();
            }
        }
    }

    // #TODO:
    OnRecycled.Broadcast(this);
}