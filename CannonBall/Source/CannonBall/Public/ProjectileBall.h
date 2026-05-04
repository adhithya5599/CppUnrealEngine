#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProjectileSoA.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "ProjectileBall.generated.h"

class UProjectileMovementComponent;
class AActor;        
class ACannon;

UCLASS()
class CANNONBALL_API AProjectileBall : public AActor
{
    GENERATED_BODY()
public:
    AProjectileBall();

    UFUNCTION(BlueprintCallable, Category = "Projectile")
    void InitVelocity(FVector InVelocity);

    UFUNCTION(BlueprintCallable, Category = "Projectile")
    void SetShooter(AActor* InShooter)
    {
        Shooter = InShooter;
    }

    AActor* GetShooter() const
    {
        return Shooter.Get();
    }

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

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
    TWeakObjectPtr<AActor> Shooter;

private:
    // Index into SoA arrays, -1 if not registered
    int32 SoAIndex = INDEX_NONE;

    // Cached pointer to subsystem
    UProjectileSoA* SoA = nullptr;
};