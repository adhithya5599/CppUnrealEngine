#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Delegates/DelegateCombinations.h"
#include "CBGameState.generated.h"

// #TODO: Delegate for FOnScoreChanged, FOnRoundEnded, FOnParalyzedChanged
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnScoreChanged, int32, ShotsFired, int32, TargetsDestroyed, int32, GoalTargets);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoundEnded, bool, bPlayerWon);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnParalyzedChanged, AActor*, Who, bool, bParalyzed);

UCLASS()
class CANNONBALL_API ACBGameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    // AI side
    // #TODO: AIShotsFired, AITargetsDestroyed, AIScoreBump
    UPROPERTY(Replicated, BlueprintReadWrite, Category = "AI")
    int32 AIShotsFired = 0;

    UPROPERTY(Replicated, BlueprintReadWrite, Category = "AI")
    int32 AITargetsDestroyed = 0;

    UPROPERTY(ReplicatedUsing = OnRep_AIScoreBump)
    int32 AIScoreBump;

    // RPCs for AI
    UFUNCTION(BlueprintCallable, Category = "Score")
    void ServerAddAIShot();

    UFUNCTION(BlueprintCallable, Category = "Score")
    void ServerAddAIDestroyed();

    UPROPERTY(Replicated, BlueprintReadWrite, Category = "Score")
    int32 ShotsFired = 0;

    UPROPERTY(Replicated, BlueprintReadWrite, Category = "Score")
    int32 TargetsDestroyed = 0;

    UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Score")
    int32 GoalTargets = 5;

    UPROPERTY(ReplicatedUsing = OnRep_PlayerScoreBump)
    int32 PlayerScoreBump = 0;

    UPROPERTY(Transient)
    bool bGuard_AIContext = false;

    // Observer signals for HUD/UI
    // #TODO: OnScoreChanged
    // #TODO: OnRoundEnded
    // #TODO: OnParalyzedChanged
    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnScoreChanged OnScoreChanged;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnRoundEnded OnRoundEnded;

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnParalyzedChanged OnParalyzedChanged;

    UFUNCTION(BlueprintCallable, Category = "Score")
    void ServerAddShot();

    UFUNCTION(BlueprintCallable, Category = "Score")
    void ServerAddDestroyed();

    UFUNCTION(BlueprintCallable, Category = "Round")
    void ServerEndRound(bool bPlayerWon);

    UFUNCTION(BlueprintCallable, Category = "Paralysis")
    void BroadcastParalyzedChanged(AActor* Who, bool bParalyzed);

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
    UFUNCTION() void OnRep_PlayerScoreBump();
    UFUNCTION() void OnRep_AIScoreBump();
};