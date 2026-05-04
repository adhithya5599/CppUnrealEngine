#include "HealthComponent.h"

void UHealthComponent::BeginPlay()
{
    Super::BeginPlay();

    // Start alive at full health.
    Health = MaxHealth;
}

void UHealthComponent::ApplyDamage(float Amount)
{
    // #TODO[1]: Early-outs:
    //   - If Amount <= 0, ignore (no negative healing here)
    //   - If already dead (Health <= 0), ignore to prevent duplicate events
    if (Amount <= 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Damage %f, should be greater than 0.0"), Amount);
        return;
    }
    if (Health <= 0)
    {
        UE_LOG(LogTemp, Display, TEXT("Player is already dead"));
        return;
    }

    // #TODO[2]: Subtract and clamp:
    //   - NewHealth = max(0, Health - Amount)
    //   - Detect the transition from >0 to ==0 (so OnZeroHealth fires exactly once)
    float NewHealth = (Health - Amount) > 0.f ? Health - Amount : 0.f;

    // #TODO[3]: Assign Health = NewHealth
    Health = NewHealth;
    // #TODO[4]: If just reached 0, broadcast the death event:
    //   - OnZeroHealth.Broadcast();
    //
    // Notes:
    //   - Keep this component generic (no Destroy calls here). The owning Actor decides
    //     what “death” means (e.g., swap mesh, spawn VFX, then Destroy in the Actor).
    if (Health == 0)
    {
        OnZeroHealth.Broadcast();
    }
}
