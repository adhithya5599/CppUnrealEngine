#include "CBGameState.h"
#include "Net/UnrealNetwork.h"

void ACBGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACBGameState, ShotsFired);
    DOREPLIFETIME(ACBGameState, TargetsDestroyed);
    DOREPLIFETIME(ACBGameState, GoalTargets);

    // #TODO: use the info AIShotsFired, AITargetsDestroyed, AIScoreBump
    DOREPLIFETIME(ACBGameState, AIShotsFired);
    DOREPLIFETIME(ACBGameState, AITargetsDestroyed);
    DOREPLIFETIME(ACBGameState, AIScoreBump);

    DOREPLIFETIME(ACBGameState, PlayerScoreBump);
}

void ACBGameState::ServerAddShot()
{
    if (!HasAuthority()) return;

    // #TODO:
    if (bGuard_AIContext)
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot Add shot for the AI"));
        return;
    }

    ++ShotsFired;
    ++PlayerScoreBump;
    OnScoreChanged.Broadcast(ShotsFired, TargetsDestroyed, GoalTargets);
}

void ACBGameState::ServerAddDestroyed()
{
    if (!HasAuthority()) return;

    // #TODO:
    if (bGuard_AIContext)
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot destroy the target for the AI"));
        return;
    }
    
    ++TargetsDestroyed;
    ++PlayerScoreBump;
    OnScoreChanged.Broadcast(ShotsFired, TargetsDestroyed, GoalTargets);
}

void ACBGameState::OnRep_PlayerScoreBump()
{
    // This is what your HUD listens to: only player counters are passed.
    // #TODO:
    if (bGuard_AIContext)
    {
        UE_LOG(LogTemp, Warning, TEXT("Cannot update player specific UI for AI"));
        return;
    }
    OnScoreChanged.Broadcast(ShotsFired, TargetsDestroyed, GoalTargets);
}

void ACBGameState::ServerAddAIShot()
{
    if (!HasAuthority()) return;

    // Enter AI guard window for the duration of this update
    // #TODO:
    const bool bPreviousGuard_AIContext = bGuard_AIContext;
    bGuard_AIContext = true;
    ++AIShotsFired;
    ++AIScoreBump;
    bGuard_AIContext = bPreviousGuard_AIContext;
}

void ACBGameState::ServerAddAIDestroyed()
{
    if (!HasAuthority()) return;

    // #TODO:
    const bool bPreviousGuard_AIContext = bGuard_AIContext;
    bGuard_AIContext = true;
    ++AITargetsDestroyed;
    ++AIScoreBump;
    bGuard_AIContext = bPreviousGuard_AIContext;
}

void ACBGameState::OnRep_AIScoreBump()
{
    // Intentionally NO OnScoreChanged broadcast here.
    // If you later add an AI HUD, create a separate AI event.
}

void ACBGameState::ServerEndRound(bool bPlayerWon)
{
    // #TODO:
    if (!HasAuthority()) return;

    //Reset the values
    ShotsFired = 0.f;

    AITargetsDestroyed = 0.f;
    AIScoreBump = 0.f;

    TargetsDestroyed = 0.f;
    PlayerScoreBump = 0.f;
    OnScoreChanged.Broadcast(ShotsFired, TargetsDestroyed, GoalTargets);
    OnRoundEnded.Broadcast(bPlayerWon);
}

void ACBGameState::BroadcastParalyzedChanged(AActor* Who, bool bParalyzed)
{
    // #TODO:
    if (!HasAuthority()) return;

    OnParalyzedChanged.Broadcast(Who, bParalyzed);
}