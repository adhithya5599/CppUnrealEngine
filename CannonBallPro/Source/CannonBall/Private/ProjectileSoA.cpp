#include "ProjectileSoA.h"

int32 UProjectileSoA::RegisterProjectile()
{
	int32 LastIndex = Positions.Emplace(FVector::ZeroVector);
	LastIndex = Velocities.Emplace(FVector::ZeroVector);
	LastIndex = Lifetimes.Emplace(0.0f);

	return LastIndex;
}

void UProjectileSoA::UnregisterProjectile(int32 Index)
{
	if (Positions.IsValidIndex(Index) && Index != Positions.Num() - 1)
	{
		Positions[Index] = Positions.Top();
	}
	Positions.Pop(EAllowShrinking::No);

	if (Velocities.IsValidIndex(Index) && Index != Velocities.Num() - 1)
	{
		Velocities[Index] = Velocities.Top();
	}
	Velocities.Pop(EAllowShrinking::No);

	if (Lifetimes.IsValidIndex(Index) && Index != Lifetimes.Num() - 1)
	{
		Lifetimes[Index] = Lifetimes.Top();
	}
	Lifetimes.Pop(EAllowShrinking::No);
}

void UProjectileSoA::Update(int32 Index, FVector& Pos, FVector& Vel, float DeltaSeconds)
{
	if (Positions.IsValidIndex(Index))
	{
		Positions[Index] = Pos;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Trying to access beyond the position index"));
	}

	if (Velocities.IsValidIndex(Index))
	{
		Velocities[Index] = Vel;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Trying to access beyond the velocity index"));
	}

	if (Lifetimes.IsValidIndex(Index))
	{
		Lifetimes[Index] += DeltaSeconds;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Trying to access beyond the lifetime index"));
	}

}

