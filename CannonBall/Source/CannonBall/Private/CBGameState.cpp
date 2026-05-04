#include "CBGameState.h"
#include "Net/UnrealNetwork.h"

void ACBGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	// Call Super, then replicate your ints using DOREPLIFETIME.
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACBGameState, ShotsFired);
	DOREPLIFETIME(ACBGameState, TargetsDestroyed);
	DOREPLIFETIME(ACBGameState, GoalTargets);
}