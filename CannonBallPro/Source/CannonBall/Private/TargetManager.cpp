// TargetManager.cpp
#include "TargetManager.h"
#include "TargetCube.h"

#include "TimerManager.h"
#include "DrawDebugHelpers.h"

ATargetManager::ATargetManager()
{
    PrimaryActorTick.bCanEverTick = false;

    SpawnArea = CreateDefaultSubobject<UBoxComponent>(TEXT("SpawnArea"));
    SetRootComponent(SpawnArea);
    SpawnArea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SpawnArea->InitBoxExtent(FVector(1000, 1000, 200));
}

void ATargetManager::BeginPlay()
{
    Super::BeginPlay();

    UWorld* W = GetWorld();
    if (!W || !TargetClass) return;

    // Pre-spawn pool
    for (int32 i = 0; i < PoolSize; ++i)
    {
        ATargetCube* Cube = W->SpawnActor<ATargetCube>(TargetClass, FTransform::Identity);
        if (!Cube) continue;

        Cube->SetActorHiddenInGame(true);
        Cube->SetActorEnableCollision(false);
        Cube->SetActorTickEnabled(false);

        Cube->OnRecycled.AddDynamic(this, &ATargetManager::HandleCubeRecycled);

        Pool.Enqueue(Cube);
    }

    ActivateUpTo(MaxActive);
}

void ATargetManager::ActivateUpTo(int32 Count)
{
    while (Active.Num() < Count && !Pool.IsEmpty())
    {
        ATargetCube* Cube = nullptr;
        Pool.Dequeue(Cube);

        if (!IsValid(Cube))
        {
            UE_LOG(LogTemp, Warning, TEXT("ActivateUpTo: dequeued invalid Cube (skipping)"));
            continue; // try next
        }

        InitCube(Cube);

        if (!PlaceRandom(Cube))
        {
            // If placement failed, put it back only if still valid
            if (IsValid(Cube))
            {
                Pool.Enqueue(Cube);
            }
            break;
        }

        Cube->SetActorHiddenInGame(false);
        Cube->SetActorEnableCollision(true);
        Cube->SetActorTickEnabled(true);

        if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Cube->GetRootComponent()))
        {
            Prim->SetSimulatePhysics(false);
        }

        SeatBySweep(Cube);

        if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Cube->GetRootComponent()))
        {
            Prim->SetSimulatePhysics(true);   // <- re-enable physics
            Prim->WakeAllRigidBodies();       // <- make sure it isn’t sleeping
        }

        Active.Add(Cube);
    }
}

void ATargetManager::InitCube(ATargetCube* Cube)
{
    const ETargetStyle Style = PickRandomStyle();
    const FTargetBehavior* Behavior = BehaviorMap.Find(Style);
    Cube->InitializeBehavior(Style, Behavior);
    Cube->ResetHealthAndVisuals();
}

bool ATargetManager::PlaceRandom(ATargetCube* Cube)
{
    if (!IsValid(Cube))
    {
        UE_LOG(LogTemp, Warning, TEXT("PlaceRandom: Cube was invalid/null"));
        return false;
    }

    // Keep harmless during placement
    Cube->SetActorHiddenInGame(true);
    Cube->SetActorEnableCollision(false);
    Cube->SetActorTickEnabled(false);

    if (UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(Cube->GetRootComponent()))
    {
        RootPrim->SetSimulatePhysics(false);
    }

    UWorld* W = GetWorld();
    if (!W) return false;

    const FVector AreaExtent = SpawnArea->GetScaledBoxExtent();
    const FVector AreaCenter = SpawnArea->GetComponentLocation();

    const FBoxSphereBounds Bounds = Cube->GetRootComponent()->Bounds;
    const float HalfHeight = Bounds.BoxExtent.Z;
    const FVector OverlapExtents = (Bounds.BoxExtent - FVector(1.f)).ComponentMax(FVector::ZeroVector);

    // Trace params
    FCollisionQueryParams QP(SCENE_QUERY_STAT(PlaceRandom), false, this);
    QP.bReturnPhysicalMaterial = false;

    // Ground trace against WorldStatic only
    FCollisionObjectQueryParams GroundObjQP;
    GroundObjQP.AddObjectTypesToQuery(ECC_WorldStatic);

    // Overlap test: only dynamic/physics
    FCollisionObjectQueryParams DynObjQP;
    DynObjQP.AddObjectTypesToQuery(ECC_WorldDynamic);
    DynObjQP.AddObjectTypesToQuery(ECC_PhysicsBody);

    for (int32 Attempt = 0; Attempt < MaxPlaceAttempts; ++Attempt)
    {
        // 1) Random XY inside area
        const FVector RandLocal(
            FMath::FRandRange(-AreaExtent.X, AreaExtent.X),
            FMath::FRandRange(-AreaExtent.Y, AreaExtent.Y),
            0.f
        );
        const FVector XY = AreaCenter + RandLocal;

        // 2) Ground trace from above
        const FVector Start = XY + FVector(0.f, 0.f, GroundTraceUp);
        const FVector End = XY - FVector(0.f, 0.f, GroundTraceDown);

        FHitResult GroundHit;
        const bool bHitGround = W->LineTraceSingleByObjectType(GroundHit, Start, End, GroundObjQP, QP);

        FVector Candidate;
        if (bHitGround)
        {
            constexpr float FloorClearance = 0.1f;
            Candidate = GroundHit.ImpactPoint;
            Candidate.Z += HalfHeight + FloorClearance;
        }
        else
        {
            // Fallback so you can see a result even if the floor trace fails
            Candidate = XY + FVector(0.f, 0.f, HalfHeight + 50.f);
//#if WITH_EDITOR
//            if (bDebugSpawning)
//                GEngine->AddOnScreenDebugMessage(-1, 1.f, FColor::Yellow, TEXT("No ground hit; fallback Z used"));
//#endif
        }

        // 3) Min separation in XY
        bool bTooClose = false;
        for (ATargetCube* Other : Active)
        {
            if (!Other) continue;
            const float DistXY = FVector::Dist2D(Candidate, Other->GetActorLocation());
            if (DistXY < MinSeparation)
            {
                bTooClose = true;
                break;
            }
        }
        if (bTooClose)
        {
//#if WITH_EDITOR
//            if (bDebugSpawning)
//                GEngine->AddOnScreenDebugMessage(-1, 1.f, FColor::Orange, TEXT("Rejected: MinSeparation"));
//#endif
            continue;
        }

        // 4) Overlap test (ignore floor/walls)
        const FCollisionShape Shape = FCollisionShape::MakeBox(OverlapExtents);
        const bool bOverlaps = W->OverlapAnyTestByObjectType(Candidate, FQuat::Identity, DynObjQP, Shape, QP);

        if (bOverlaps)
        {
//#if WITH_EDITOR
//            if (bDebugSpawning)
//                GEngine->AddOnScreenDebugMessage(-1, 1.f, FColor::Red, TEXT("Rejected: Overlap with dynamic/physics"));
//#endif
            continue;
        }

        // 5) Place (teleport) at safe candidate; final seating done later via sweep
        Cube->SetActorLocation(Candidate, /*bSweep=*/false);

#if WITH_EDITOR
        if (bDrawDebug)
        {
            DrawDebugLine(W, Start, End, bHitGround ? FColor::Green : FColor::Red, false, 1.0f, 0, 1.0f);
            if (bHitGround) DrawDebugPoint(W, GroundHit.ImpactPoint, 8.f, FColor::Cyan, false, 1.0f);
            DrawDebugBox(W, Candidate, OverlapExtents, FColor::Green, false, 1.0f, 0, 1.0f);
        }
#endif
        return true;
    }

//#if WITH_EDITOR
//    if (bDebugSpawning)
//        GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Red, TEXT("Failed all spawn attempts"));
//#endif
    return false;
}

void ATargetManager::SeatBySweep(ATargetCube* Cube)
{
    if (!Cube) return;
    UWorld* W = GetWorld();
    if (!W) return;

    UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(Cube->GetRootComponent());
    if (!RootPrim) return;

    // Ensure collision is enabled, physics OFF for seating
    Cube->SetActorEnableCollision(true);
    RootPrim->SetSimulatePhysics(false);

    const FVector Up(0, 0, 1);
    const FVector Start = Cube->GetActorLocation() + Up * 200.f;
    Cube->SetActorLocation(Start, /*bSweep=*/false);

    const FVector End = Start - Up * 10000.f;
    FHitResult Hit;
    const bool bBlocked = Cube->SetActorLocation(End, /*bSweep=*/true, &Hit, ETeleportType::None);

#if WITH_EDITOR
    if (bDrawDebug)
    {
        DrawDebugLine(W, Start, End, bBlocked ? FColor::Green : FColor::Red, false, 2.0f, 0, 1.0f);
        if (Hit.bBlockingHit) DrawDebugPoint(W, Hit.ImpactPoint, 10.f, FColor::Cyan, false, 2.0f);
    }
#endif
}

void ATargetManager::HandleCubeRecycled(ATargetCube* Cube)
{
    if (!IsValid(Cube))
    {
        UE_LOG(LogTemp, Warning, TEXT("HandleCubeRecycled: invalid Cube (ignoring)"));
        return;
    }

    Active.Remove(Cube);

    Cube->SetActorHiddenInGame(true);
    Cube->SetActorEnableCollision(false);
    Cube->SetActorTickEnabled(false);

    // Only enqueue if still valid
    if (IsValid(Cube))
    {
        Pool.Enqueue(Cube);
    }

    FTimerHandle T;
    GetWorldTimerManager().SetTimer(T, [this]()
        {
            ActivateUpTo(MaxActive);
        }, RespawnDelay, false);
}

ETargetStyle ATargetManager::PickRandomStyle() const
{
    return (FMath::RandBool() ? ETargetStyle::Metal : ETargetStyle::Generic);
}