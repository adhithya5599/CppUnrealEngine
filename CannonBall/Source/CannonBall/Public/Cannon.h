#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Cannon.generated.h"

class UFloatingPawnMovement;
class UArrowComponent;
class UAimPreviewComponent;

UCLASS(Blueprintable)
class CANNONBALL_API ACannon : public APawn
{
    GENERATED_BODY()
public:
    ACannon();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RapidFire|Values")
    int32 RapidFireCount = 10;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RapidFire|Values")
    float RapidFireShotInterval = 0.08f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RapidFire|Values")
    float RapidFireCooldown = 30.f;

    UFUNCTION(BlueprintCallable, Category = "Cannon")
    void Fire(float AngleDeg, float SpeedMS);

    UFUNCTION(BlueprintCallable, Category = "Cannon")
    void ResetCanFire() { bCanFire = true; }

    void SpawnOneProjectile(float AngleDeg, float SpeedMS);
    // #TODO:

    UFUNCTION(BlueprintPure)
    bool IsRapidFireReadBP() const;
    
    UFUNCTION(BlueprintPure)
    float GetRapidFireCoolDown() const;

    UFUNCTION(BlueprintPure)
    float GetRapidFireRemaining() const;

    UFUNCTION(BlueprintPure)
    float GetRapidFireProgress() const;

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
    virtual void OnConstruction(const FTransform& Transform) override;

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

    // Anchor + Prop (hat/crown)
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Head", meta = (AllowPrivateAccess = "true"))
    USceneComponent* HeadAnchor;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon|Head", meta = (AllowPrivateAccess = "true"))
    UStaticMeshComponent* HeadProp;

    // small local-space offset for the prop (this is “B” in A*B)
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

private:
    // Input
    UFUNCTION() void OnFirePressed();
    UFUNCTION() void OnAimPressed();
    UFUNCTION() void OnAimReleased();
    UFUNCTION() void OnRapidFirePressed();

    void MoveForward(float Value);
    void MoveRight(float Value);
    void TurnYaw(float Value);
    void ZoomAxis(float Value);
    void ApplyAimMode(bool bAiming);

    void DoRapidFireShot();
    bool IsRapidFireReady() const;

    void AlignProp();

    FTimerHandle RapidFireTimerHandle;
    int32 RapidFireShotsRemaining = 0;
    double NextRapidFireReadyTime = 0.0;

    float CurrentAngleDeg = 45.f;
    float CurrentSpeedMS = 800.f;
};