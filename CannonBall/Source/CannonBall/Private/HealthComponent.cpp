#include "HealthComponent.h"
#include "CBGameState.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/MeshComponent.h"

UHealthComponent::UHealthComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UHealthComponent::BeginPlay()
{
    Super::BeginPlay();
    Health = MaxHealth;
    GS = GetWorld() ? GetWorld()->GetGameState<ACBGameState>() : nullptr;
    // #TODO:
    EnsureDynMaterial();
}

void UHealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UHealthComponent::ApplyDamage(float Amount)
{
    const float Old = Health;
    Health = FMath::Clamp(Health - Amount, 0.f, MaxHealth);

    // New pipeline: always broadcast health change
    OnHealthChanged.Broadcast(Health, Health - Old);

    // Backward-compat: broadcast zero only on the transition to zero
    if (Old > 0.f && Health <= 0.f)
    {
        OnZeroHealth.Broadcast();
    }
}

void UHealthComponent::RegisterProjectileHit()
{
    // #TODO:
    ++HitStreak;
}

// #TODO: implement EnsureDynMaterial()
void UHealthComponent::EnsureDynMaterial()
{
    if (ParalyzedDMI)
    {
        return;
    }

    UMeshComponent* Body = GetOwner()->FindComponentByClass<UMeshComponent>();
    if (!Body || Body->GetNumMaterials() <= 0) return;

    ParalyzedDMI = Body->CreateAndSetMaterialInstanceDynamic(0);
    if (!ParalyzedDMI) return;
    static const FName Param(TEXT("TintColor"));
    ParalyzedDMI->SetVectorParameterValue(Param, BaseColor);
}