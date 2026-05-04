#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RadialImpulseBurst.generated.h"

class URadialForceComponent;

UCLASS()
class CANNONBALL_API ARadialImpulseBurst : public AActor
{
    GENERATED_BODY()
public:
    ARadialImpulseBurst();

    /** Configure before BeginPlay if you spawn and then call Init immediately. */
    UFUNCTION(BlueprintCallable, Category = "Impulse")
    void Init(float InRadius, float InStrength, bool bInVelChange, bool bInLinearFalloff);

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category = "Impulse")
    USceneComponent* Root;

    UPROPERTY(VisibleAnywhere, Category = "Impulse")
    URadialForceComponent* Radial;

    float Radius = 300.f;
    float Strength = 2000.f;
    bool bVelChange = true;
    bool bLinearFalloff = true;
};