#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ProjectileSoA.generated.h"

UCLASS()
class CANNONBALL_API UProjectileSoA : public UGameInstanceSubsystem
{
	GENERATED_BODY()
	
	public:

		TArray<FVector> Positions;
		TArray<FVector> Velocities;
		TArray<float> Lifetimes;

		int32 RegisterProjectile();
		void UnregisterProjectile(int32 Index);

		void Update(int32 Index, FVector& Pos, FVector& Vel, float DeltaSeconds);
};