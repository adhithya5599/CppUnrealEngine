#include "ProjectileBall.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Logging.h"

AProjectileBall::AProjectileBall()
{
    PrimaryActorTick.bCanEverTick = false;

    Mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh");
    SetRootComponent(Mesh);
    Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Mesh->SetNotifyRigidBodyCollision(true);
    Mesh->OnComponentHit.AddDynamic(this, &AProjectileBall::OnHit);

    Move = CreateDefaultSubobject<UProjectileMovementComponent>("Move");
    Move->InitialSpeed = 0.f;
    Move->MaxSpeed = 3000.f;
    Move->ProjectileGravityScale = 1.f;
    Move->bRotationFollowsVelocity = true;

    SetReplicates(false);
    SetCanBeDamaged(false);
    InitialLifeSpan = 15.f;
}

void AProjectileBall::BeginPlay()
{
    Super::BeginPlay();
    UE_LOG(LogCannon, Verbose, TEXT("Projectile spawned: %s at %s"), *GetName(), *GetActorLocation().ToString());
}

void AProjectileBall::InitVelocity(FVector InVelocity)
{
    if (Move){
        Move->Velocity = InVelocity;
    }
}

void AProjectileBall::OnHit(UPrimitiveComponent* HitComp, AActor* Other, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
    if (!Other || Other==this || Other==GetOwner()) return;
    Destroy();
}
