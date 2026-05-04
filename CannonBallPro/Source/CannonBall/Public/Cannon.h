#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Cannon.generated.h"

class UFloatingPawnMovement;
class UArrowComponent;
class UAimPreviewComponent;

// Forward declarations for new pattern classes (local, minimal coupling)
class IFireCommand;
class ICannonState;

UCLASS(Blueprintable)
class CANNONBALL_API ACannon : public APawn
{
    GENERATED_BODY()
public:
    ACannon();

    UFUNCTION(BlueprintCallable, Category = "Cannon")
    void Fire(float AngleDeg, float SpeedMS);

    UFUNCTION(BlueprintCallable, Category = "Cannon")
    void ResetCanFire() { bCanFire = true; }

    // Spawns one projectile immediately (no bCanFire gate / no FireCooldown)
    void SpawnOneProjectile(float AngleDeg, float SpeedMS);

    // === Rapid Fire (G key) ===
    UFUNCTION() void OnRapidFirePressed();
    void DoRapidFireShot();
    bool IsRapidFireReady() const;

    UPROPERTY(EditAnywhere, Category = "Combat|RapidFire")
    int32 RapidFireCount = 5;

    UPROPERTY(EditAnywhere, Category = "Combat|RapidFire", meta = (ClampMin = "0.01"))
    float RapidFireShotInterval = 0.08f; // seconds between shots

    UPROPERTY(EditAnywhere, Category = "Combat|RapidFire", meta = (ClampMin = "0.0"))
    float RapidFireCooldown = 5.f; // seconds

    UFUNCTION(BlueprintPure, Category = "RapidFire")
    bool IsRapidFireReadyBP() const { return IsRapidFireReady(); }

    UFUNCTION(BlueprintPure, Category = "RapidFire")
    float GetRapidFireCooldown() const { return RapidFireCooldown; }        // total secs

    UFUNCTION(BlueprintPure, Category = "RapidFire")
    float GetRapidFireRemaining() const;

    /** 0..1 fraction of cooldown complete (1 = ready) */
    UFUNCTION(BlueprintPure, Category = "RapidFire")
    float GetRapidFireProgress() const;

    FTimerHandle RapidFireTimerHandle;
    int32 RapidFireShotsRemaining = 0;
    double NextRapidFireReadyTime = 0.0;
    // Latest player-selected aim we should shoot with
    float CurrentAngleDeg = 45.f;
    float CurrentSpeedMS = 800.f;

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void PossessedBy(AController* NewController) override;

    // #TODO: add OnChargedFirePressed and OnChargedFireReleased functionalities here
    UFUNCTION() void OnChargedFirePressed();
    UFUNCTION() void OnChargedFireReleased();

    // Components
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Components", meta = (AllowPrivateAccess = "true"))
    USceneComponent* Root;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Components", meta = (AllowPrivateAccess = "true"))
    UStaticMeshComponent* Body;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Components", meta = (AllowPrivateAccess = "true"))
    USceneComponent* Muzzle;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Components", meta = (AllowPrivateAccess = "true"))
    UArrowComponent* MuzzleArrow;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Camera", meta = (AllowPrivateAccess = "true"))
    USpringArmComponent* SpringArm;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Camera", meta = (AllowPrivateAccess = "true"))
    UCameraComponent* Camera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Components", meta = (AllowPrivateAccess = "true"))
    UFloatingPawnMovement* Movement;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Components", meta = (AllowPrivateAccess = "true"))
    UAimPreviewComponent* AimPreview;

    // NEW: Anchor + Prop (hat/crown)
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Head", meta = (AllowPrivateAccess = "true"))
    USceneComponent* HeadAnchor;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Head", meta = (AllowPrivateAccess = "true"))
    UStaticMeshComponent* HeadProp;

    // Author a small local-space offset for the prop (this is “B” in A*B)
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Head")
    FTransform PropOffset = FTransform(FRotator(0, 0, 0), FVector(0, 0, 15), FVector(1, 1, 1));

    // Movement
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Movement", meta = (ClampMin = "0"))
    float TurnSpeedDegPerSec = 90.f;

    // Camera zoom & aim
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Camera")
    float MinArmLen = 500.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Camera")
    float MaxArmLen = 2500.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Camera")
    float ZoomStep = 150.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Camera")
    float NormalFOV = 90.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Camera")
    float AimFOV = 70.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Movement")
    float NormalTurnSpeed = 90.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Movement")
    float AimTurnSpeed = 45.f;

    // Firing config
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon")
    TSubclassOf<class AProjectileBall> ProjectileClass;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon", meta = (ClampMin = "0"))
    float FireCooldown = 0.5f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon")
    bool bDebugDraw = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Defaults")
    float DefaultAngleDeg = 45.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Defaults")
    float DefaultSpeedMS = 800.f;

    bool bCanFire = true;

    // #TODO: Implement === Charged Shot member variables ===
    bool bIsCharging = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Charged Shot")
    double ChargeStartTime = 0.0f;

    //Clamp hold time
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Charged Shot")
    float MaxChargeSeconds = 1.5f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Charged Shot")
    float MinChargeMultiplier = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Charged Shot")
    float MaxChargeMultiplier = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Charged Shot")
    float ChargedHeatPerShot = 0.6f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Charged Shot")
    float ChargePreviewScale = 1.0f;

    float CurrentChargeSpeedMs = 0.0f;

public:
    void DriveAimPreview();

private:
    // Input
    UFUNCTION() void OnFirePressed();
    UFUNCTION() void OnAimPressed();
    UFUNCTION() void OnAimReleased();

    void MoveForward(float Value);
    void MoveRight(float Value);
    void TurnYaw(float Value);
    void ZoomAxis(float Value);
    void ApplyAimMode(bool bAiming);

    // Compute HeadProp final world transform = HeadAnchorWorld * PropOffset
    void AlignProp();

    // simple bindings (kept local to minimize file sprawl) ===
    TMap<FName, IFireCommand*> CommandBindings;
    void BindCommands();               // called from SetupInput
    void HandleAction(FName Action);   // tiny dispatcher

    UFUNCTION() void OnFireNormal();
    UFUNCTION() void OnFireRapid();
    UFUNCTION() void OnFireCharged();

    // color feedback & simple state machine hook ===
    UMaterialInstanceDynamic* BodyDMI = nullptr;
public:
    // #TODO:
    void SetCannonColor(const FLinearColor& Color);
    void ChangeState(ICannonState* NextState);
    
    ICannonState* GetIdleState() const;
    ICannonState* GetAimingState() const;
    ICannonState* GetReloadState() const;
    ICannonState* GetOverheatedState() const;

private:
    // #TODO:
    ICannonState* CurrentState = nullptr;
    //// Concrete states kept private & small (no extra files for minimal-change)
    ICannonState* Idle = nullptr;
    ICannonState* Aiming = nullptr;
    ICannonState* Reload = nullptr;
    ICannonState* Overheated = nullptr;
    // Very light overheating toy variable (for state demo)
    float Heat = 0.f;
    float HeatPerShot = 0.35f;
    float OverheatThreshold = 1.0f;
    bool  bBlockFire = false;

    // allow rapid fire to have a lower per-shot heat cost
    UPROPERTY(EditAnywhere, Category = "Cannon|Heat", meta = (ClampMin = "0.0"))
    float HeatPerShotRapid = 0.18f;

public:
    // Small helpers used by states
    void BlockFiring(bool b) { bBlockFire = b; }
    bool IsFiringBlocked() const { return bBlockFire; }
    void ResetHeat() { Heat = 0.f; }
    void AddHeat(float D) { Heat = FMath::Clamp(Heat + D, 0.f, 2.f); }
    float GetHeat() const { return Heat; }
};