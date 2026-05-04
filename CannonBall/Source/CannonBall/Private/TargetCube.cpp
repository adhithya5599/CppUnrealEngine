#include "TargetCube.h"
#include "HealthComponent.h"
#include "ProjectileBall.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "CBGameMode.h"

// forward-declare our mode to notify on death
class ACBGameMode;

ATargetCube::ATargetCube()
{
    PrimaryActorTick.bCanEverTick = false;

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh");
    SetRootComponent(Mesh);

    // #TODO (HINT): Set collision on mesh so projectiles block & generate hits:
    Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    // #TODO (HINT): Create the health component subobject:
    HealthComp = CreateDefaultSubobject<UHealthComponent>("HealthComp");
    
    Tags.Add(TEXT("Target"));
}

void ATargetCube::BeginPlay()
{
    Super::BeginPlay();
    // #TODO (HINT): Bind zero-health delegate:
    // HealthComp->OnZeroHealth.DoSomething();
    HealthComp->OnZeroHealth.AddDynamic(this, &ATargetCube::OnZeroHealth);
}

void ATargetCube::OnHit(UPrimitiveComponent* HitComp, AActor* Other, UPrimitiveComponent* OtherComp,
    FVector NormalImpulse, const FHitResult& Hit)
{
    if (!Other || Other == this) return;

    // Only react to our projectile class
    if (Other->IsA(AProjectileBall::StaticClass()))
    {
        // Damage from projectile speed: map 0..2000 cm/s -> 5..50 dmg
        const float Speed = Other->GetVelocity().Size();
        const float Damage = FMath::GetMappedRangeValueClamped(FVector2D(0.f, 2000.f), FVector2D(5.f, 50.f), Speed);
        HealthComp->ApplyDamage(Damage);
    }
}

void ATargetCube::OnZeroHealth()
{
    Die();
}

void ATargetCube::Die()
{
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
    Destroy();
}