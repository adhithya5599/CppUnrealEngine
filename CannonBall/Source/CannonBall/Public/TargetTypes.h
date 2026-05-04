#pragma once
#include "CoreMinimal.h"
#include "TargetTypes.generated.h"

UENUM(BlueprintType)
enum class ETargetStyle : uint8
{
    Metal   UMETA(DisplayName = "Metal"),
    Generic UMETA(DisplayName = "Generic")
};

USTRUCT(BlueprintType)
struct CANNONBALL_API FTargetBehavior
{
    GENERATED_BODY()

    /** Material to apply to the cube mesh for this style (slot 0). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior|Visual")
    UMaterialInterface* StyleMaterial = nullptr;

    /** Optional (used by Metal): Decal material to spawn at impact point. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior|Metal")
    UMaterialInterface* ImpactDecal = nullptr;

    /** World size for the decal cube (x=y=z). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior|Metal", meta = (ClampMin = "1.0"))
    float DecalSize = 32.f;

    /** Used by Generic: Radial impulse radius (cm). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior|Generic", meta = (ClampMin = "0.0"))
    float RadialRadius = 300.f;

    /** Used by Generic: Impulse strength. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior|Generic")
    float RadialStrength = 2000.f;

    /** If true, impulse is treated as a velocity change (ignores mass). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior|Generic")
    bool bVelChange = true;

    /** Linear falloff (true) vs no falloff (false). */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior|Generic")
    bool bLinearFalloff = true;
};