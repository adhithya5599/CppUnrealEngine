#include "EnemyCannonAIComponent.h"
#include "Cannon.h"
#include "TargetCube.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"

UEnemyCannonAIComponent::UEnemyCannonAIComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UEnemyCannonAIComponent::BeginPlay()
{
    Super::BeginPlay();
    // #TODO:
    Cannon = Cast<ACannon>(GetOwner());
    PlayerActor = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
    CurrentSpeedMS = BaseSpeedMS;
    GetWorld()->GetTimerManager().SetTimer(ReplanTimer, this, &UEnemyCannonAIComponent::Replan, ReplanInterval, true);
}

void UEnemyCannonAIComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (GetWorld())
    {
        GetWorld()->GetTimerManager().ClearTimer(ReplanTimer);
    }
    Super::EndPlay(EndPlayReason);
}

void UEnemyCannonAIComponent::TickComponent(float Dt, ELevelTick, FActorComponentTickFunction*)
{
    if (!Cannon.IsValid())
    {
        return;
    }

    // Cadence
    FireCooldownLeft = FMath::Max(0.f, FireCooldownLeft - Dt);

    // Think
    switch (Mode)
    {
        case EEnemyAIMode::AttackPlayer:
        {
            Think_AttackPlayer(Dt);
            break;
        }
        case EEnemyAIMode::FarmTargets:
        {
            Think_FarmTargets(Dt);
            break;
        }
    }
}

void UEnemyCannonAIComponent::Replan()
{
    // #TODO:
    float RandomValue = FMath::FRandRange(0.f, 1.f);
    if (RandomValue < AttackBias)
    {
        Mode = EEnemyAIMode::AttackPlayer;
        CurrentSpeedMS = BaseSpeedMS + SpeedJitter;
        if (PlayerActor.IsValid())
        {
            CurrentAimPoint = PlayerActor->GetActorLocation();
        }
    }
    else
    {
        Mode = EEnemyAIMode::FarmTargets;
        CurrentSpeedMS = BaseSpeedMS - SpeedJitter;
        CurrentAimPoint = PickBestTargetCube()->GetActorLocation();
    }
}

void UEnemyCannonAIComponent::Think_AttackPlayer(float Dt)
{
    if (!Cannon.IsValid() || !PlayerActor.IsValid())
    {
        return;
    }

    const FVector Start = Cannon->GetActorLocation();
    const FVector Target = bLeadPlayer ? PredictFuturePosition(PlayerActor.Get(), Start, CurrentSpeedMS) : PlayerActor->GetActorLocation();// #TODO:
    CurrentAimPoint = Target;
    AimYawToward(CurrentAimPoint, Dt);
    TryFireSolution();
}

void UEnemyCannonAIComponent::Think_FarmTargets(float Dt)
{
    if (!Cannon.IsValid())
    {
        return;
    }

    // #TODO:
    auto TargetCube = PickBestTargetCube();
    if (TargetCube != nullptr)
    {
        CurrentAimPoint = TargetCube->GetActorLocation();
        AimYawToward(CurrentAimPoint, Dt);
        TryFireSolution();
    }
}

void UEnemyCannonAIComponent::AimYawToward(const FVector& ToTarget, float Dt)
{
    if (!Cannon.IsValid())
    {
        return;
    }

    // #TODO:
    FVector DirectionToTarget = ToTarget - Cannon->GetActorLocation();
    double AimYaw = static_cast<double>(FMath::FixedTurn(Cannon->GetActorRotation().Yaw, DirectionToTarget.Rotation().Yaw, (AimYawRateDeg * Dt)));
    Cannon->SetActorRotation(FRotator(Cannon->GetActorRotation().Pitch, AimYaw, Cannon->GetActorRotation().Roll));
}

void UEnemyCannonAIComponent::TryFireSolution()
{
    if (!Cannon.IsValid())
    {
        return;
    }
    // #TODO:
    if (FireCooldownLeft > 0.f)
    {
        return;
    }
    
    FVector DirectionToTarget = CurrentAimPoint - Cannon->GetActorLocation();
    float FireFacingDeg = static_cast<float>(FMath::Abs(FMath::FindDeltaAngleDegrees(Cannon->GetActorRotation().Yaw, DirectionToTarget.Rotation().Yaw)));
    if (FireFacingDeg < FireFacingToleranceDeg)
    {
        float RandomChance = FMath::FRandRange(0.f, 1.f);
        if (RandomChance < RapidFireChance)
        {
            Cannon->OnRapidFirePressed();
        }
        else
        {
            if (FindBallisticAngle(Cannon->GetActorLocation(), CurrentAimPoint, CurrentSpeedMS, Cannon->CurrentAngleDeg, true))
            {
                Cannon->Fire(Cannon->CurrentAngleDeg, CurrentSpeedMS);
            }
            else
            {
                Cannon->Fire(45.f, CurrentSpeedMS);
            }
        }
    }
}

bool UEnemyCannonAIComponent::FindBallisticAngle(const FVector& Start, const FVector& Target, float Speed, float& OutAngleDeg, bool bPreferLowArc) const
{
    const FVector D = Target - Start;

    const double X = FVector(D.X, D.Y, 0).Size();
    const double Y = D.Z;

    const double V2 = double(Speed) * double(Speed);
    const double G = FMath::Abs(GetWorld()->GetGravityZ());

    const double RootTerm = (V2 * V2) - G * (G * X * X + 2.0 * Y * V2);
    if (RootTerm < 0.0)
    {
        return false;
    }

    const double Root = FMath::Sqrt(RootTerm);

    const double TanLow = (V2 - Root) / (G * X);
    const double TanHigh = (V2 + Root) / (G * X);

    const double Theta = bPreferLowArc ? FMath::Atan(TanLow) : FMath::Atan(TanHigh);

    OutAngleDeg = FMath::RadiansToDegrees(Theta);
    return FMath::IsFinite(OutAngleDeg);
}

FVector UEnemyCannonAIComponent::PredictFuturePosition(AActor* Target, const FVector& From, float Speed) const
{
    if (!Target)
    {
        return From;
    }

    const FVector P0 = Target->GetActorLocation();
    const FVector V = Target->GetVelocity(); // works for Pawns/Characters with movement

    // Naive flight-time estimate using horizontal distance
    const float DistXY = FVector(P0.X - From.X, P0.Y - From.Y, 0.f).Size();
    const float t = (Speed > 1.f) ? DistXY / Speed : 0.f;

    return P0 + FVector(V.X, V.Y, 0.f) * t; // lead only in XY
}

ATargetCube* UEnemyCannonAIComponent::PickBestTargetCube() const
{
    float BestScore = -BIG_NUMBER;
    ATargetCube* Best = nullptr;

    for (TActorIterator<ATargetCube> It(GetWorld()); It; ++It)
    {
        ATargetCube* Cube = *It;
        if (!Cube || Cube->IsHidden())
        {
            continue;
        }

        const float Dist = FVector::Dist(Cannon->GetActorLocation(), Cube->GetActorLocation());
        const float Score = 10000.f / (Dist + 1.f); // prefer nearer cubes, cheap heuristic

        if (Score > BestScore)
        {
            BestScore = Score;
            Best = Cube;
        }
    }

    return Best;
}