#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Delegates/DelegateCombinations.h"
#include "HealthComponent.generated.h"

class ACBGameState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChanged, float, NewHealth, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnZeroHealth);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CANNONBALL_API UHealthComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UHealthComponent();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
    float MaxHealth = 100.f;

    UPROPERTY(BlueprintReadOnly, Category = "Health")
    float Health = 100.f;

    // fires on any health change
    UPROPERTY(BlueprintAssignable)
    FOnHealthChanged OnHealthChanged;

    // Backward-compat: fires exactly once when health transitions to zero
    UPROPERTY(BlueprintAssignable)
    FOnZeroHealth OnZeroHealth;

    UFUNCTION(BlueprintCallable, Category = "Damage")
    void ApplyDamage(float Amount);

    UFUNCTION(BlueprintCallable, Category = "Paralysis")
    void RegisterProjectileHit();

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    // #TODO:
    int32 HitStreak = 0;

    // Visual feedback
    // #TODO:
    UPROPERTY()
    UMaterialInstanceDynamic* ParalyzedDMI = nullptr;

    FLinearColor BaseColor = FLinearColor::White;
    FLinearColor ParalyzedColor = FLinearColor::Red;

    void EnsureDynMaterial();

    UPROPERTY()
    ACBGameState* GS = nullptr;
};