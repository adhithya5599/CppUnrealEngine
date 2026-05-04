#include "ProjectileBall.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ProjectileSoA.h"
#include "HealthComponent.h"
#include "CBGameMode.h"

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

    if (UGameInstance* GI = GetGameInstance())
    {
        SoA = GI->GetSubsystem<UProjectileSoA>();
        if (SoA)
        {
            SoAIndex = SoA->RegisterProjectile();
        }
    }
}

void AProjectileBall::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (SoA && SoAIndex != INDEX_NONE)
    {
        const FVector Pos = GetActorLocation();
        const FVector Vel = Move ? Move->Velocity : FVector::ZeroVector;
        SoA->Update(SoAIndex, Pos, Vel, DeltaSeconds);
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

    if (Other)
    {
        if (UHealthComponent* HC = Other->FindComponentByClass<UHealthComponent>())
        {
            HC->RegisterProjectileHit();
        }
    }

    if (SoA && SoAIndex != INDEX_NONE)
    {
        SoA->UnregisterProjectile(SoAIndex);
        SoAIndex = INDEX_NONE;
    }

    Destroy();

    if (UWorld* W = GetWorld())
    {
        if (ACBGameMode* GM = W->GetAuthGameMode<ACBGameMode>())
        {
            //GM->NotifyShotFired(); // count shot on impact lifecycle end (or when spawned if you prefer)
        }
    }
}