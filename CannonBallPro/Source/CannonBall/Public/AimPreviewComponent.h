#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AimPreviewComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CANNONBALL_API UAimPreviewComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UAimPreviewComponent();

    // Toggle & parameters (editable and callable from blueprint/HUD)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AimPreview")
    bool bEnabled = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AimPreview", meta = (ClampMin = "5", ClampMax = "300"))
    int32 SampleCount = 250;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AimPreview", meta = (ClampMin = "0.01", ClampMax = "0.2"))
    float TimeStep = 0.05f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AimPreview", meta = (ClampMin = "0.02", ClampMax = "0.5"))
    float DrawInterval = 0.01f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AimPreview")
    FLinearColor PathColor = FLinearColor(0.15f, 0.7f, 1.f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AimPreview")
    float LineThickness = 5.0f;

    // bullseye at the predicted impact point
    //UPROPERTY(EditAnywhere, Category = "Preview|Impact")
    //bool bDrawImpactMarker = true;

    //UPROPERTY(EditAnywhere, Category = "Preview|Impact", meta = (ClampMin = "1.0"))
    //float ImpactMarkerRadius = 100.0f;

    //UPROPERTY(EditAnywhere, Category = "Preview|Impact", meta = (ClampMin = "0.1"))
    //float ImpactMarkerThickness = 3.0f;

    //UPROPERTY(EditAnywhere, Category = "Preview|Impact", meta = (ClampMin = "0.01"))
    //float ImpactMarkerDuration = 0.01f;

    //UPROPERTY(EditAnywhere, Category = "Preview|Impact")
    //FLinearColor ImpactMarkerColor = FLinearColor(1.0f, 0.0f, 0.043f); //Red-ish

    // Input from HUD
    UFUNCTION(BlueprintCallable, Category = "AimPreview")
    void SetAim(float InAngleDeg, float InSpeedMS);

    // Where we’ll cast from; set to your cannon’s Muzzle (a SceneComponent)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AimPreview")
    USceneComponent* Muzzle = nullptr;

    // Output for HUD
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AimPreview")
    bool bHasImpact = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AimPreview")
    FVector ImpactPoint = FVector::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AimPreview")
    float ImpactDistance = 0.f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AimPreview")
    bool bHasTargetImpact = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AimPreview")
    FVector TargetImpactPoint = FVector::ZeroVector;

    UFUNCTION(BlueprintPure, Category = "AimPreview")
    float GetAngleDeg() const { return AngleDeg; }

    UFUNCTION(BlueprintPure, Category = "AimPreview")
    float GetSpeedMS() const { return SpeedMS; }


protected:
    virtual void BeginPlay() override;

private:
    float AngleDeg = 45.f;
    float SpeedMS = 800.f;

    FTimerHandle DrawTimer;

    void DrawPreview();
    bool SegmentTraceStop(const FVector& From, const FVector& To, FHitResult& OutHit) const;
};