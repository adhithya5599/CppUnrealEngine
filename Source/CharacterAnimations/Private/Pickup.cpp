#include "Pickup.h"
#include "Components/SphereComponent.h"
#include "Interaction.h"

APickup::APickup()
{
	PrimaryActorTick.bCanEverTick = false;

	bNetLoadOnClient = true;
	bReplicates = true;
	SetReplicatingMovement(true);

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pickup"));
	PickupMesh->SetupAttachment(RootComponent);
	PickupMesh->SetIsReplicated(true);

	SphereCollision = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere Collision"));
	SphereCollision->SetupAttachment(RootComponent);
}

void APickup::NotifyActorBeginOverlap(AActor* OverlappingActor)
{
	Super::NotifyActorBeginOverlap(OverlappingActor);

	if (!OverlappingActor->HasAuthority()) return;

	// New Interface technique
	// Server only activity
	if (OverlappingActor->Implements<UInteraction>())
	{
		IInteraction::Execute_UpdatePickupCount(OverlappingActor);
		Destroy();
	}
}

void APickup::BeginPlay()
{
	Super::BeginPlay();
	
}

