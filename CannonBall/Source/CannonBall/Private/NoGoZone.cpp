// Fill out your copyright notice in the Description page of Project Settings.

#include "NoGoZone.h"
#include <Components/BoxComponent.h>
#include "Cannon.h"

// Sets default values
ANoGoZone::ANoGoZone()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Cast<USceneComponent>(Box));
	Box->SetBoxExtent(FVector(300.f, 10.f, 200.f));

	Box->SetCollisionProfileName(TEXT("Trigger"));
	Box->SetGenerateOverlapEvents(true);
	Box->OnComponentBeginOverlap.AddDynamic(this, &ANoGoZone::OnOverlap);
}

// Called when the game starts or when spawned
void ANoGoZone::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ANoGoZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ANoGoZone::OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!StartSpotActor)
	{
		return;
	}

	ACannon* Cannon = Cast<ACannon>(OtherActor);
	if (Cannon)
	{
		FTransform InitialTransform = StartSpotActor->GetActorTransform();
		Cannon->SetActorLocationAndRotation(InitialTransform.GetLocation(), InitialTransform.GetRotation(), false, 0, ETeleportType::TeleportPhysics);
	}
}

