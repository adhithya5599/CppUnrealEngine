#pragma once

#include "CoreMinimal.h"
#include "TargetTypes.generated.h"
	
UENUM(BlueprintType) enum class ETargetStyle : uint8
{
	Metal UMETA(DisplayName="Decals"),
	Generic UMETA(DisplayName="Radial Impulse")
};
	

USTRUCT(BlueprintType)
struct CANNONBALL_API FTargetBehavior
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Behavior|Visual")
	UMaterialInterface* StyleMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Behavior|Metal")
	UMaterialInterface* ImpactDecal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Behavior|Metal", meta=(ClampMin="1.0"))
	float DecalSize;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Behavior|Generic", meta=(ClampMin="0.0"))
	float RadialRadius;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Behavior|Generic")
	float RadialStrength;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior|Generic")
	bool bVelChange;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior|Generic")
	bool bLinerFalloff;
};