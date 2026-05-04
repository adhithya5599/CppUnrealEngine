#include "EnemyCannonAIComponent.h"
#include "Cannon.h"
#include "TargetCube.h"
#include "CBGameState.h"
#include "Engine/World.h"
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

    Cannon = Cast<ACannon>(GetOwner());
    PlayerActor = UGameplayStatics::GetPlayerPawn(this, 0);

    CurrentSpeedMS = BaseSpeedMS;

    GS = GetWorld() ? GetWorld()->GetGameState<ACBGameState>() : nullptr;

    // Default simple program if none provided
    // #TODO:
    if (Program.IsEmpty())
    {
        FAIInstruction Item;
        Item.Op = EAIByteCodeOp::SCORE_FOCUS;
        Item.Arg = 2.f;
        IP = Program.Add(Item);

        Item.Op = EAIByteCodeOp::FIRE_NORMAL;
        Item.Arg = 4.f;
        Program.Add(Item);

        Item.Op = EAIByteCodeOp::FIRE_RAPID;
        Item.Arg = 10.f;
        Program.Add(Item);
    }
    Timer = 0.f;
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

void UEnemyCannonAIComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    FireCooldownLeft = FMath::Max(0.f, FireCooldownLeft - DeltaTime);

    ExecCurrent(DeltaTime);

    // Aim/solve/fire based on the current mode
    // #TODO:
    Mode == EEnemyAIMode::AttackPlayer ? Think_AttackPlayer(DeltaTime) : Think_FarmAgents(DeltaTime);
}

void UEnemyCannonAIComponent::ExecCurrent(float DeltaTime)
{
    // #TODO:
    if (!Cannon.IsValid() || Program.IsEmpty()) return;
    switch (Program[IP].Op)
    {
        case EAIByteCodeOp::WAIT:

            Timer += DeltaTime;
            if (Timer >= Program[IP].Arg)
            {
                Timer = 0.f;
                Next();
            }
            break;
        
        case EAIByteCodeOp::FIRE_NORMAL:

            if (!bScoreFocus && FireCooldownLeft <= 0.f)
            {
                const FVector Start = Cannon->GetActorLocation();
                const FVector To = CurrentAimPoint - Start;

                float AngleDeg = 45.f;
                bool bHasArc = FindBallisticAngle(Start, CurrentAimPoint, CurrentSpeedMS, AngleDeg, /*low*/ true);

                if (!bHasArc)
                {
                    bHasArc = FindBallisticAngle(Start, CurrentAimPoint, CurrentSpeedMS, AngleDeg, /*low*/ false);
                }

                if (bHasArc)
                {
                    Cannon->Fire(AngleDeg, CurrentSpeedMS);
                }
                else
                {
                    // Aimed fallback: pitch toward the target based on height and horizontal distance
                    const float FlatDist = FVector(To.X, To.Y, 0.f).Size();
                    const float FallbackDeg = FMath::Clamp(
                        FMath::RadiansToDegrees(FMath::Atan2(To.Z, FlatDist)),
                        5.f, 60.f); // keep it reasonable

                    Cannon->Fire(FallbackDeg, CurrentSpeedMS);
                }

                FireCooldownLeft = Program[IP].Arg;
                Next();
            }
            break;

        case EAIByteCodeOp::FIRE_RAPID:

            if (!bScoreFocus && FireCooldownLeft <= 0.f)
            {
                Cannon->OnRapidFirePressed();
                FireCooldownLeft = Program[IP].Arg;
            }
            Next();
            break;

        case EAIByteCodeOp::SCORE_FOCUS:

            bScoreFocus = true;
            Timer += DeltaTime;
            if (Timer >= Program[IP].Arg)
            {
                bScoreFocus = false;
                Timer = 0.f;
                Next();
            }
            break;

        default:
            UE_LOG(LogTemp, Warning, TEXT("No suitable byte code operation of the AI was found"));
            break;
    }
}

void UEnemyCannonAIComponent::Next()
{
    IP++;
    // #TODO:
    if (IP > Program.Num() - 1)
    {
        IP = bLoop ? 0 : Program.Num() - 1;
    }
    
}

void UEnemyCannonAIComponent::Replan()
{
    // Pick a mode with bias toward attacking the player
    const float p = FMath::FRand();
    Mode = (p < AttackBias) ? EEnemyAIMode::AttackPlayer : EEnemyAIMode::FarmTargets;

    // Pick a slightly jittered speed
    CurrentSpeedMS = BaseSpeedMS + FMath::FRandRange(-SpeedJitter, +SpeedJitter);

    // Seed an aim point
    if (Mode == EEnemyAIMode::AttackPlayer && PlayerActor.IsValid())
    {
        CurrentAimPoint = PlayerActor->GetActorLocation();
    }
    else if (Mode == EEnemyAIMode::FarmTargets)
    {
        if (ATargetCube* T = PickBestTargetCube())
        {
            CurrentAimPoint = T->GetActorLocation();
        }
    }
}

// #TODO: Implement Think_AttackPlayer here
void UEnemyCannonAIComponent::Think_AttackPlayer(float DeltaSeconds)
{
    if (!Cannon.IsValid() || !PlayerActor.IsValid()) return;

    FVector Start = Cannon->GetActorLocation();
    CurrentAimPoint = bLeadPlayer ? PredictFuturePosition(PlayerActor.Get(), Start, CurrentSpeedMS) : PlayerActor->GetActorLocation();
    AimYawToward(CurrentAimPoint, DeltaSeconds);
    TryFireSolution();
}

// #TODO: Implement Think_FarmTargets here
void UEnemyCannonAIComponent::Think_FarmAgents(float DeltaSeconds)
{
    if (!Cannon.IsValid()) return;

    ATargetCube* Cube = PickBestTargetCube();
    if (Cube != nullptr)
    {
        CurrentAimPoint = Cube->GetActorLocation();
        AimYawToward(CurrentAimPoint, DeltaSeconds);
        TryFireSolution();
    }
}

void UEnemyCannonAIComponent::AimYawToward(const FVector& ToTarget, float Dt)
{
    if (!Cannon.IsValid())
    {
        return;
    }

    //const FRotator Cur = Cannon->GetActorRotation();
    //const float WantYaw = ToTarget.Rotation().Yaw;
    //const float NewYaw = FMath::FixedTurn(Cur.Yaw, WantYaw, AimYawRateDeg * Dt);

    //Cannon->SetActorRotation(FRotator(0.f, NewYaw, 0.f));

    //This is what I used in the previous assignment to ensure that the AI points towards the target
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
    if (FireCooldownLeft > 0.f)
    {
        return;
    }

    const FVector Start = Cannon->GetActorLocation();
    const FVector To = CurrentAimPoint - Start;

    const float WantYaw = To.Rotation().Yaw;
    const float FacingDiff = FMath::Abs(FMath::FindDeltaAngleDegrees(Cannon->GetActorRotation().Yaw, WantYaw));

    if (FacingDiff < FireFacingToleranceDeg)
    {
        // Occasionally start a rapid-fire burst (uses your cannon’s existing logic)
        if (FMath::FRand() < RapidFireChance)
        {
            // NOTE: We only press; we do not call OnRapidFireReleased(),
            // assuming your cannon handles burst/stop internally.
            Cannon->OnRapidFirePressed();
        }
        else
        {
            // Solve for a ballistic angle; try low arc, then high arc, else flat fallback
            float AngleDeg = 45.f;
            bool bHasArc = FindBallisticAngle(Start, CurrentAimPoint, CurrentSpeedMS, AngleDeg, /*low*/ true);
            if (!bHasArc)
            {
                bHasArc = FindBallisticAngle(Start, CurrentAimPoint, CurrentSpeedMS, AngleDeg, /*low*/ false);
            }

            if (bHasArc)
            {
                Cannon->Fire(AngleDeg, CurrentSpeedMS);
            }
            else
            {
                // Aimed fallback: pitch toward the target based on height and horizontal distance
                const float FlatDist = FVector(To.X, To.Y, 0.f).Size();
                const float FallbackDeg = FMath::Clamp(
                    FMath::RadiansToDegrees(FMath::Atan2(To.Z, FlatDist)),
                    5.f, 60.f); // keep it reasonable

                Cannon->Fire(FallbackDeg, CurrentSpeedMS);
            }
        }

        FireCooldownLeft = MinFireInterval;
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