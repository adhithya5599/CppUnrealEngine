#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ProjectileSoA.generated.h"

/**
 * Struct-of-Arrays storage for projectile data (Data Locality demo).
 * Kept very small and self-contained.
 */
UCLASS()
class CANNONBALL_API UProjectileSoA : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    TArray<FVector> Positions;
    TArray<FVector> Velocities;
    TArray<float>   Lifetimes;

    /** Register returns dense index into arrays */
    UFUNCTION(BlueprintCallable, Category = "ProjectileSoA")
    int32 RegisterProjectile()
    {
        const int32 Idx = Positions.Add(FVector::ZeroVector);
        Velocities.Add(FVector::ZeroVector);
        Lifetimes.Add(0.f);
        return Idx;
    }

    /** Swap-pop removal to keep arrays dense */
    UFUNCTION(BlueprintCallable, Category = "ProjectileSoA")
    void UnregisterProjectile(int32 Index)
    {
        if (!Positions.IsValidIndex(Index)) return;

        const int32 Last = Positions.Num() - 1;
        if (Index != Last)
        {
            Positions[Index] = Positions[Last];
            Velocities[Index] = Velocities[Last];
            Lifetimes[Index] = Lifetimes[Last];
        }

        Positions.RemoveAt(Last, 1, EAllowShrinking::No);
        Velocities.RemoveAt(Last, 1, EAllowShrinking::No);
        Lifetimes.RemoveAt(Last, 1, EAllowShrinking::No);
    }

    /** Update a single projectile’s row */
    UFUNCTION(BlueprintCallable, Category = "ProjectileSoA")
    void Update(int32 Index, const FVector& Pos, const FVector& Vel, float DeltaSeconds)
    {
        if (!Positions.IsValidIndex(Index)) return;
        Positions[Index] = Pos;
        Velocities[Index] = Vel;
        Lifetimes[Index] += DeltaSeconds;
    }
};