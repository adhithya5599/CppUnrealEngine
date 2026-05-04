#include "CBGameState.h"
#include "Net/UnrealNetwork.h"

void ACBGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	// #TODO (HINT): Always call Super, then replicate your ints using DOREPLIFETIME.
	//	HINT: DOREPLIFETIME(DoSomething);
	// and do this for ShotsFired, TargetsDestroyed and GoalTargets
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACBGameState, ShotsFired);
	DOREPLIFETIME(ACBGameState, TargetsDestroyed);
	DOREPLIFETIME(ACBGameState, GoalTargets);
}