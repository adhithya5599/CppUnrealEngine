#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProjectileBall.generated.h"

class UProjectileMovementComponent;
class UProjectileSoA;

UCLASS()
class CANNONBALL_API AProjectileBall : public AActor
{
    GENERATED_BODY()
public:
    AProjectileBall();

    UFUNCTION(BlueprintCallable, Category = "Projectile")
    void InitVelocity(FVector InVelocity);

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (AllowPrivateAccess = "true"))
    class UStaticMeshComponent* Mesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (AllowPrivateAccess = "true"))
    UProjectileMovementComponent* Move;

    UFUNCTION()
    void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
        FVector NormalImpulse, const FHitResult& Hit);

private:
    // Index into SoA arrays, -1 if not registered
    // #TODO:
    int32 SoAIndex = INDEX_NONE;

    //// Cached pointer to subsystem
    UProjectileSoA* SoA = nullptr;
};