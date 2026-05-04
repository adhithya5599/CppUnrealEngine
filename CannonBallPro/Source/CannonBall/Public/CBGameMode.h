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

private:
    void CheckRoundEnd();

    ACBGameState* GS = nullptr;
    UPROPERTY(EditAnywhere, Category = "Score") int32 ShotLimit = 100;
};