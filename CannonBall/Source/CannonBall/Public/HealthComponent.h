#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnZeroHealth);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CANNONBALL_API UHealthComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health", meta = (ClampMin = "0.1"))
    float MaxHealth = 65.f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
    float Health = 1.f;

    UPROPERTY(BlueprintAssignable, Category = "Health")
    FOnZeroHealth OnZeroHealth;

    UFUNCTION(BlueprintCallable, Category = "Health")
    void ApplyDamage(float Amount);

protected:
    virtual void BeginPlay() override;
};