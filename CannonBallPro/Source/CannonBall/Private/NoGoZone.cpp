#include "NoGoZone.h"
#include "Components/BoxComponent.h"
#include "Cannon.h"         
#include "GameFramework/PawnMovementComponent.h"

ANoGoZone::ANoGoZone()
{
    PrimaryActorTick.bCanEverTick = false;

    Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
    SetRootComponent(Box);
    Box->InitBoxExtent(FVector(300, 10, 200)); // thin wall-like zone
    Box->SetCollisionProfileName(TEXT("Trigger"));
    Box->SetGenerateOverlapEvents(true);
    Box->OnComponentBeginOverlap.AddDynamic(this, &ANoGoZone::OnOverlap);
}

void ANoGoZone::BeginPlay()
{
    Super::BeginPlay();
    // Ensure “Trigger” preset overlaps pawn channel
}

void ANoGoZone::OnOverlap(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp,
    int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
    if (!StartSpotActor) return;

    // Only handle the Cannon pawn
    if (ACannon* Cannon = Cast<ACannon>(Other))
    {
        Cannon->SetActorLocation(StartSpotActor->GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics);
        Cannon->SetActorRotation(StartSpotActor->GetActorRotation(), ETeleportType::TeleportPhysics);

        // Stop movement immediately so we don’t slide back into walls
        if (UPawnMovementComponent* Move = Cannon->GetMovementComponent())
        {
            Move->StopMovementImmediately();
        }
    }
}