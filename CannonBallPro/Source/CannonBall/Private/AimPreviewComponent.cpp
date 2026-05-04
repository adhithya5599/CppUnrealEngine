#include "AimPreviewComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UAimPreviewComponent::UAimPreviewComponent()
{
    // We intentionally avoid per-frame Tick; a timer is cheaper & sufficient for a preview.
    PrimaryComponentTick.bCanEverTick = false;
}

void UAimPreviewComponent::BeginPlay()
{
    Super::BeginPlay();

    // Start a repeating timer to draw the path every DrawInterval seconds.
    if (GetWorld())
    {
        GetWorld()->GetTimerManager().SetTimer(
            DrawTimer, this, &UAimPreviewComponent::DrawPreview, DrawInterval, true);
    }
}

void UAimPreviewComponent::SetAim(float InAngleDeg, float InSpeedMS)
{
    // Cache current aim settings from the HUD.
    // (Keep units consistent. UE distances/accel are in cm; you may want m/s * 100 when used.)
    AngleDeg = InAngleDeg;
    SpeedMS = InSpeedMS;
}

// Convenience: world gravity as an acceleration vector (Z is negative).
static inline FVector GravityAccel(const UWorld* World)
{
    const float G = World ? World->GetGravityZ() : -980.f; // cm/s^2
    return FVector(0.f, 0.f, G);
}

bool UAimPreviewComponent::SegmentTraceStop(const FVector& From, const FVector& To, FHitResult& OutHit) const
{
    // A single segment trace for the preview. Keep params simple & fast.
    FCollisionQueryParams P(TEXT("AimPreviewTrace"), /*TraceComplex*/ false, GetOwner());
    P.bReturnPhysicalMaterial = false;

    return GetWorld()->LineTraceSingleByChannel(OutHit, From, To, ECC_Visibility, P);
}

void UAimPreviewComponent::DrawPreview()
{
    // Guardrails: disabled, no world, or no muzzle — nothing to draw.
    if (!bEnabled || !GetWorld() || !Muzzle) return;

    // Reset outputs each pass
    bHasImpact = false;
    ImpactPoint = FVector::ZeroVector;
    ImpactDistance = 0.f;

    // ---- INITIAL CONDITIONS -------------------------------------------------
    const FVector Start = Muzzle->GetComponentLocation();
    const FRotator LaunchRot = Muzzle->GetComponentRotation() + FRotator(AngleDeg, 0.0, 0.0);
    const FVector V0 = LaunchRot.Vector() * (SpeedMS);               // keep unit system consistent with your HUD
    const FVector G = GravityAccel(GetWorld());

    // ------------------------------------------------------------------------
    FVector Prev = Start;
    float   T = 0.f;
    float   Dist = 0.f;

    for (int32 i = 1; i <= SampleCount; ++i)
    {
        T += TimeStep;

        // Ballistic: S(t) = S0 + V0*t + 0.5 * G * t^2
        const FVector Pos = Start + V0 * T + 0.5f * G * (T * T);

        // Trace the segment Prev -> Pos.
        FHitResult Hit;
        if (SegmentTraceStop(Prev, Pos, Hit))
        {
            // Only publish impact to the HUD if the hit actor is a TargetCube (tag "Target").
            const AActor* HitActor = Hit.GetActor();
            const bool bIsTarget = (HitActor && HitActor->ActorHasTag(TEXT("Target")));
            bHasTargetImpact = bIsTarget;                              
            TargetImpactPoint = bIsTarget ? Hit.ImpactPoint : FVector::ZeroVector;  

            // Always draw the preview up to the hit (exactly like before)
            DrawDebugLine(GetWorld(), Prev, Hit.ImpactPoint, PathColor.ToFColor(true), false, DrawInterval, 0, LineThickness);


            // #TODO: Implement Bullseye marker at impact ===
            FVector ImpactNormal = Hit.ImpactNormal.GetSafeNormal();

            double NonParallelVector = 0.f;
            FVector AxisVector = FVector::ZeroVector;
            if (FMath::Abs(ImpactNormal.Dot(FVector::YAxisVector)) < FMath::Abs(ImpactNormal.Dot(FVector::XAxisVector)))
            {
                AxisVector = FVector::YAxisVector;
                NonParallelVector = FMath::Abs(ImpactNormal.Dot(AxisVector));
            }
            else
            {
                AxisVector = FVector::XAxisVector;
                NonParallelVector = FMath::Abs(ImpactNormal.Dot(AxisVector));
            }
            FVector YAxis = (AxisVector - (AxisVector.Dot(ImpactNormal) * ImpactNormal)).GetSafeNormal();
            FVector ZAxis = ImpactNormal ^ YAxis;

            DrawDebugCircle(GetWorld(), Hit.ImpactPoint, 100.f, 12, FColor::Red, false, DrawInterval, 0, 3.f, YAxis, ZAxis);
            DrawDebugCircle(GetWorld(), Hit.ImpactPoint, 50.f, 12, FColor::Red, false, DrawInterval, 0, 3.f, YAxis, ZAxis);
            
            if (bIsTarget)
            {
                bHasImpact = true;                       // HUD will now update
                ImpactPoint = Hit.ImpactPoint;
            }

            Dist += FVector::Distance(Prev, Hit.ImpactPoint);
            ImpactDistance = Dist;

            // Draw a small marker at the hit (optional visual; same as before)
            DrawDebugSphere(GetWorld(), Hit.ImpactPoint, 12.f, 12, FColor::Yellow, false, DrawInterval, 0, 1.5f);

            // Stop sampling at first hit (unchanged)
            return;
        }

        // No hit: draw the segment and continue sampling.
        DrawDebugLine(GetWorld(), Prev, Pos, PathColor.ToFColor(true), false, DrawInterval, 0, LineThickness);
        Dist += FVector::Distance(Prev, Pos);
        Prev = Pos;
    }

    // If we never hit anything, still publish total arc length so HUD can show a distance.
    ImpactDistance = Dist;
}