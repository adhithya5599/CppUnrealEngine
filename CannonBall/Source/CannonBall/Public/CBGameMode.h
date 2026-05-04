#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CBGameMode.generated.h"

class ACBGameState;

UCLASS()
class CANNONBALL_API ACBGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintCallable, Category = "Score")
    void NotifyShotFired();

    UFUNCTION(BlueprintCallable, Category = "Score")
    void NotifyTargetDestroyed();

    UFUNCTION(BlueprintCallable, Category = "Score")
    void NotifyAIShotFired();

    UFUNCTION(BlueprintCallable, Category = "Score")
    void NotifyAITargetDestroyed();

    // Call when time runs out or player loses by rule
    UFUNCTION(BlueprintCallable, Category = "Round")
    void ForceLose();

    UFUNCTION(BlueprintCallable, Category = "Round")
    void ForceWin();

    // #TODO: bLastShotByAI
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Score")
    bool bLastShotByAI = false;

private:
    void CheckRoundEnd();
    void EndRound(bool bPlayerWon);

    UPROPERTY()
    ACBGameState* GS = nullptr;

    UPROPERTY(EditAnywhere, Category = "Score")
    int32 ShotLimit = 1000;

    UPROPERTY(EditAnywhere, Category = "Round")
    bool bAutoEndOnGoal = true;
};