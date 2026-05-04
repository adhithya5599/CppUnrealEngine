#include "Weapon.h"
#include "Components/SphereComponent.h"
//#include "GameFramework/Character.h"
#include "Interaction.h"

// Sets default values
AWeapon::AWeapon()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	sceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Scene Root"));
	SetRootComponent(sceneRoot);

	weaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Weapon"));
	weaponMesh->SetupAttachment(sceneRoot);
	weaponMesh->SetIsReplicated(true);

	SphereCollision = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere Collision"));
	SphereCollision->SetupAttachment(sceneRoot);
}

// Called when the game starts or when spawned
void AWeapon::BeginPlay()
{
	Super::BeginPlay();

}

// Called every frame
void AWeapon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AWeapon::NotifyActorBeginOverlap(AActor* OverlappingActor)
{
	Super::NotifyActorBeginOverlap(OverlappingActor);

	if (!OverlappingActor->HasAuthority()) return;
	
	// New Interface technique
	// Server only activity
	if (OverlappingActor->Implements<UInteraction>())
	{
		USkeletalMeshComponent* Mesh = IInteraction::Execute_GetSkeletalMesh(OverlappingActor);
		this->SetOwner(OverlappingActor);
		this->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("WeaponSocket"));

		IInteraction::Execute_LoadBullets(OverlappingActor, BulletsValue);
	}

	// Old technique
	/*ACharacter* overlappedCharacter = Cast<ACharacter>(OverlappingActor);

	if (HasAuthority() && overlappedCharacter)
	{
		this->SetOwner(OverlappingActor);
		this->AttachToComponent(overlappedCharacter->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("WeaponSocket"));
	}*/
}

void AWeapon::PullTrigger()
{
	UE_LOG(LogTemp, Display, TEXT("BANG!!"));
}

