// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RadialImpulseBurst.generated.h"

class URadialForceComponent;

UCLASS()
class CANNONBALL_API ARadialImpulseBurst : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ARadialImpulseBurst();

	UFUNCTION(BlueprintCallable, Category = "Impulse")
	void Init(float InRadius, float InStrength, bool bInVelChange, bool bInLinearFalloff);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

private:
	float RadiusField = 500.f;
	float ImpulseStrength = 1000.0f;
	bool bVelocityChange = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Impulse|Components", meta = (AllowPrivateAccess = "true"))
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Impulse|Components", meta = (AllowPrivateAccess = "true"))
	URadialForceComponent* Radial;
};
