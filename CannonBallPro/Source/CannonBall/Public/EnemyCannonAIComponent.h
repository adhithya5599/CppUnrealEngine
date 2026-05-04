#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EnemyCannonAIComponent.generated.h"

class ACannon;
class ATargetCube;

UENUM(BlueprintType)
enum class EEnemyAIMode : uint8
{
    AttackPlayer,
    FarmTargets
};

/**
 * Minimal Enemy AI: aims and fires only (no movement, no evade, no teleport handling).
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CANNONBALL_API UEnemyCannonAIComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UEnemyCannonAIComponent();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

public:
    // === Mode / Planning ===
    UPROPERTY(EditAnywhere, Category = "AI|General")
    EEnemyAIMode Mode = EEnemyAIMode::AttackPlayer;

    /** How often we reconsider our goal (player vs. targets). */
    UPROPERTY(EditAnywhere, Category = "AI|General", meta = (ClampMin = "0.25"))
    float ReplanInterval = 1.25f;

    /** Bias toward attacking the player (0..1). */
    UPROPERTY(EditAnywhere, Category = "AI|General", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float AttackBias = 0.70f; // 70% AttackPlayer, 30% FarmTargets

    // === Firing / Cadence ===
    /** Base muzzle speed in Unreal units/second. */
    UPROPERTY(EditAnywhere, Category = "AI|Fire", meta = (ClampMin = "300"))
    float BaseSpeedMS = 2400.0f;

    /** Random +/- added to BaseSpeedMS each replan. */
    UPROPERTY(EditAnywhere, Category = "AI|Fire", meta = (ClampMin = "0"))
    float SpeedJitter = 250.0f;

    /** Minimal time between shots. */
    UPROPERTY(EditAnywhere, Category = "AI|Fire", meta = (ClampMin = "0.05"))
    float MinFireInterval = 0.385f;

    /** Must face within this yaw to fire. */
    UPROPERTY(EditAnywhere, Category = "AI|Fire", meta = (ClampMin = "1.0"))
    float FireFacingToleranceDeg = 3.0f;

    /** Chance to start a rapid-fire burst instead of a single shot. */
    UPROPERTY(EditAnywhere, Category = "AI|Fire", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float RapidFireChance = 0.12f;

    /** If true, use simple lead prediction when aiming at the player. */
    UPROPERTY(EditAnywhere, Category = "AI|Fire")
    bool bLeadPlayer = true;

    // === Aiming ===
    /** How fast we turn to face the target (deg/sec). */
    UPROPERTY(EditAnywhere, Category = "AI|Aim", meta = (ClampMin = "10"))
    float AimYawRateDeg = 140.0f;

private:
    // References
    TWeakObjectPtr<ACannon> Cannon;
    TWeakObjectPtr<AActor>  PlayerActor;

    // Planning
    FTimerHandle ReplanTimer;
    FVector CurrentAimPoint = FVector::ZeroVector;
    float   CurrentSpeedMS = 2400.0f;

    // Fire cadence
    float FireCooldownLeft = 0.0f;

private:
    // Core logic
    void Replan();

    void Think_AttackPlayer(float DeltaSeconds);
    void Think_FarmTargets(float DeltaSeconds);

    void AimYawToward(const FVector& ToTarget, float DeltaSeconds);
    void TryFireSolution();

    // Helpers
    bool  FindBallisticAngle(const FVector& Start, const FVector& Target, float Speed, float& OutAngleDeg, bool bPreferLowArc) const;
    FVector PredictFuturePosition(AActor* Target, const FVector& From, float Speed) const;
    ATargetCube* PickBestTargetCube() const;
};