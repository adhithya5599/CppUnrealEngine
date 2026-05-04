#include "ProjectileBall.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ProjectileSoA.h"

AProjectileBall::AProjectileBall()
{
    PrimaryActorTick.bCanEverTick = true;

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

    // #TODO:
    SoA = GetGameInstance()->GetSubsystem<UProjectileSoA>();
    if (SoA != nullptr)
    {
        SoAIndex = SoA->RegisterProjectile();
        FVector Position = GetActorLocation();
        FVector Velocity = FVector::ZeroVector;
        if (Move != nullptr)
        {
            Velocity = Move->Velocity;
        }
        float Lifetime = 0.f;
        SoA->Update(SoAIndex, Position, Velocity, Lifetime);
    }
}

void AProjectileBall::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // #TODO:
    SoAIndex = SoA->RegisterProjectile();
    if (SoA != nullptr && SoAIndex != INDEX_NONE)
    {
        FVector Position = GetActorLocation();
        FVector Velocity = FVector::ZeroVector;
        if (Move != nullptr)
        {
            Velocity = Move->Velocity;
        }
        SoA->Update(SoAIndex, Position, Velocity, DeltaSeconds);
    }
}

void AProjectileBall::InitVelocity(FVector InVelocity)
{
    if (Move)
    {
        Move->Velocity = InVelocity;
    }
}

void AProjectileBall::OnHit(UPrimitiveComponent* HitComp, AActor* Other, UPrimitiveComponent* OtherComp,
    FVector NormalImpulse, const FHitResult& Hit)
{
    if (!Other || Other == this || Other == GetOwner()) return;

    // #TODO:
    if (SoA != nullptr && SoAIndex != INDEX_NONE)
    {
        SoA->UnregisterProjectile(SoAIndex);
        SoAIndex = INDEX_NONE;
    }

    Destroy();
}