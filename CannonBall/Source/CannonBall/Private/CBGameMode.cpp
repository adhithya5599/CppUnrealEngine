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

    // #TODO:
    if (bLastShotByAI)
    {
        NotifyAIShotFired();
        bLastShotByAI = false;
        return;
    }
    
    if (HasAuthority())
    {
        GS->ServerAddShot();
    }
    CheckRoundEnd();
}

void ACBGameMode::NotifyTargetDestroyed()
{
    if (!GS) GS = GetGameState<ACBGameState>();
    if (!GS) return;

    // #TODO:
    if (HasAuthority())
    {
        GS->ServerAddDestroyed();
    }
    CheckRoundEnd();
}


void ACBGameMode::CheckRoundEnd()
{
    if (!GS) return;

    // #TODO:
    if (GS->TargetsDestroyed >= GS->GoalTargets)
    {
        EndRound(true);
        ForceWin();
    }
    else if (GS->AITargetsDestroyed >= GS->GoalTargets)
    {
        EndRound(false);
        ForceLose();
    }
    else if (GS->ShotsFired >= ShotLimit)
    {
        EndRound(false);
        ForceLose();
    }
}

void ACBGameMode::EndRound(bool bPlayerWon)
{
    // #TODO:
    if (!GS) GS = GetGameState<ACBGameState>();

    UE_LOG(LogTemp, Log, TEXT("ROUND OVER ::=> PlayerWon = %d | Shots: %d, Hits: %d / AI Hits: %d | Goal: %d"), bPlayerWon ? 1 : 0, GS ? GS->ShotsFired : -1, GS ? GS->TargetsDestroyed : -1, GS ? GS->AITargetsDestroyed : -1, GS ? GS->GoalTargets : -1);
}

void ACBGameMode::NotifyAIShotFired()
{
    if (!GS) GS = GetGameState<ACBGameState>();
    if (!GS) return;

    // #TODO:
    if (HasAuthority())
    {
        GS->ServerAddAIShot();
    }
    CheckRoundEnd();
}

void ACBGameMode::NotifyAITargetDestroyed()
{
    if (!GS) GS = GetGameState<ACBGameState>();
    if (!GS) return;

    // #TODO:
    if (HasAuthority())
    {
        GS->ServerAddAIDestroyed();
    }
    CheckRoundEnd();
}

void ACBGameMode::ForceLose()
{
    if (!GS) GS = GetGameState<ACBGameState>();
    if (!GS) return;

    if (HasAuthority())
    {
        GS->ServerEndRound(false);
    }
}

void ACBGameMode::ForceWin()
{
    if (!GS) GS = GetGameState<ACBGameState>();
    if (!GS) return;

    if (HasAuthority())
    {
        GS->ServerEndRound(true);
    }
}