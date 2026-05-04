#include "CBGameMode.h"
#include "CBGameState.h"
#include "Engine/World.h"

void ACBGameMode::BeginPlay()
{
    Super::BeginPlay();
    GS = GetGameState<ACBGameState>();
}

void ACBGameMode::NotifyShotFired()
{
    if (!GS) GS = GetGameState<ACBGameState>();
    if (!GS) return;

    // #TODO (HINT): Increment server-side shot count and re-check round end.
    GS->ShotsFired++;
    CheckRoundEnd();
}

void ACBGameMode::NotifyTargetDestroyed()
{
    if (!GS) GS = GetGameState<ACBGameState>();
    if (!GS) return;

    // #TODO (HINT): Increment server-side destroy count and re-check round end.
    GS->TargetsDestroyed++;
    CheckRoundEnd();
}

void ACBGameMode::CheckRoundEnd()
{
    if (!GS) return;

    const bool bGoalMet = (GS->TargetsDestroyed >= GS->GoalTargets); // #TODO (HINT): if TargetsDestroyed are greater than or equal to something
    const bool bOutOfAmmo = (GS->ShotsFired >= ShotLimit); // #TODO (HINT): if ShotsFired destroyed are greater than or equal to something 

    if (bGoalMet || bOutOfAmmo)
    {
        // For this assignment: log a message; you can open a UI or reset level here
        UE_LOG(LogTemp, Log, TEXT("ROUND OVER — Shots: %d, Hits: %d / Goal: %d"),
            GS->ShotsFired, GS->TargetsDestroyed, GS->GoalTargets);
    }
}