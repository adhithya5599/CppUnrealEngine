#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "CBGameState.generated.h"

UCLASS()
class CANNONBALL_API ACBGameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Score")
    int32 ShotsFired = 0;

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Score")
    int32 TargetsDestroyed = 0;

    UPROPERTY(Replicated, BlueprintReadOnly, Category = "Score")
    int32 GoalTargets = 15;

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};