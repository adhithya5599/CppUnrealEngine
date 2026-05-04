// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NoGoZone.generated.h"

class UBoxComponent;

UCLASS()
class CANNONBALL_API ANoGoZone : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ANoGoZone();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="NoGoZone|Values")
	AActor* StartSpotActor;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NoGoZone|Components", meta = (AllowPrivateAccess = "true"))
	UBoxComponent* Box;
};
