#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/BoxComponent.h"
#include "TargetTypes.h"
#include "TargetManager.generated.h"

class ATargetCube;

UCLASS()
class CANNONBALL_API ATargetManager : public AActor
{
    GENERATED_BODY()
public:
    ATargetManager();

    // Pool settings
    UPROPERTY(EditAnywhere, Category = "Pool") int32 PoolSize = 20;
    UPROPERTY(EditAnywhere, Category = "Pool") int32 MaxActive = 5;
    UPROPERTY(EditAnywhere, Category = "Pool") TSubclassOf<ATargetCube> TargetClass;

    // Spawn area
    UPROPERTY(VisibleAnywhere, Category = "Pool")
    UBoxComponent* SpawnArea;

    // Style map
    UPROPERTY(EditAnywhere, Category = "Behavior")
    TMap<ETargetStyle, FTargetBehavior> BehaviorMap;

    UPROPERTY(EditAnywhere, Category = "Pool", meta = (ClampMin = "0.0"))
    float RespawnDelay = 0.75f;

    // Spawn tuning
    UPROPERTY(EditAnywhere, Category = "Pool|Spawn")
    float GroundTraceUp = 600.0f;

    UPROPERTY(EditAnywhere, Category = "Pool|Spawn")
    float GroundTraceDown = 5000.0f;

    UPROPERTY(EditAnywhere, Category = "Pool|Spawn")
    float MinSeparation = 120.0f;

    UPROPERTY(EditAnywhere, Category = "Pool|Spawn")
    int32 MaxPlaceAttempts = 24;

    // Debug
    UPROPERTY(EditAnywhere, Category = "Pool|Debug")
    bool bDebugSpawning = true;

    UPROPERTY(EditAnywhere, Category = "Pool|Debug")
    bool bDrawDebug = true;

protected:
    virtual void BeginPlay() override;

private:
    // Delegate handler from cubes
    UFUNCTION()
    void HandleCubeRecycled(ATargetCube* Cube);

    void ActivateUpTo(int32 Count);
    void InitCube(ATargetCube* Cube);
    bool PlaceRandom(ATargetCube* Cube);
    void SeatBySweep(ATargetCube* Cube); // sweep down to floor after enabling collision
    
    ETargetStyle PickRandomStyle() const; // #TODO: uncomment after defining TargetTypes.h

    TQueue<ATargetCube*> Pool;
    TArray<ATargetCube*> Active;
};