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

    UFUNCTION(BlueprintCallable, Category = "Cannon")
    void Fire(float AngleDeg, float SpeedMS);

    UFUNCTION(BlueprintCallable, Category = "Cannon")
    void ResetCanFire() { bCanFire = true; }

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

    // Movement
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Movement", meta = (ClampMin = "0"))
    float TurnSpeedDegPerSec = 90.f;

    // Camera zoom & aim
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Camera")
    float MinArmLen = 300.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Camera")
    float MaxArmLen = 1200.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cannon|Camera")
    float ZoomStep = 120.f;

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

    // Defaults used by keyboard 'Fire' when no HUD is used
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

    void MoveForward(float Value);
    void MoveRight(float Value);
    void TurnYaw(float Value);
    void ZoomAxis(float Value);

    void ApplyAimMode(bool bAiming);
};