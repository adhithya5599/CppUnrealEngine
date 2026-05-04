#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TargetTypes.h"
#include "TargetCube.generated.h"

class UStaticMeshComponent;
class UHealthComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCubeRecycled, ATargetCube*, Cube);

UCLASS()
class CANNONBALL_API ATargetCube : public AActor
{
    GENERATED_BODY()
public:
    ATargetCube();

    // #TODO: uncomment after defining TargetTypes.h
    void InitializeBehavior(ETargetStyle InStyle, const FTargetBehavior* InBehavior);
    void ResetHealthAndVisuals();

    UPROPERTY(EditAnywhere, Category = "Target")
    float DestroyHealthThreshold = 35.f;

    UPROPERTY(BlueprintAssignable, Category = "Target|Events")
    FOnCubeRecycled OnRecycled;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Target", meta = (AllowPrivateAccess = "true"))
    UStaticMeshComponent* Mesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Target", meta = (AllowPrivateAccess = "true"))
    UHealthComponent* HealthComp;

    UFUNCTION()
    void OnHit(UPrimitiveComponent* HitComp, AActor* Other, UPrimitiveComponent* OtherComp,
        FVector NormalImpulse, const FHitResult& Hit);

    UFUNCTION()
    void OnZeroHealth();

    void DieOrRecycle();

private:
    // #TODO: uncomment and use
    ETargetStyle    Style = ETargetStyle::Generic;
    FTargetBehavior Behavior;

    void SpawnImpactEffect(const FHitResult& Hit);
    void ApplyStyleMaterial();
};