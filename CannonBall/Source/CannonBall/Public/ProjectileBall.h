#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProjectileBall.generated.h"

UCLASS()
class CANNONBALL_API AProjectileBall : public AActor
{
    GENERATED_BODY()
public:
    AProjectileBall();

    UFUNCTION(BlueprintCallable, Category="Projectile")
    void InitVelocity(FVector InVelocity);

protected:
    virtual void BeginPlay() override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Projectile", meta=(AllowPrivateAccess="true"))
    class UStaticMeshComponent* Mesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Projectile", meta=(AllowPrivateAccess="true"))
    class UProjectileMovementComponent* Move;

    UFUNCTION()
    void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
};
