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
    // #TODO[1]: Start position should be the muzzle's world location.
    const FVector Start = Muzzle->GetComponentLocation();            // HINT: Muzzle->GetComponentLocation()

    // #TODO[2]: Compute the launch rotation:
    //   - Begin with the muzzle's ComponentRotation()
    //   - Add a pitch offset by AngleDeg (positive pitch = up)
    const FRotator LaunchRot = Muzzle->GetComponentRotation() + FRotator(AngleDeg, 0, 0);     // HINT: Muzzle->GetComponentRotation() + FRotator(AngleDeg,0,0)

    // #TODO[3]: Build initial velocity from the launch direction:
    //   - Direction = LaunchRot.Vector()
    //   - Speed should be in cm/s (UE length units) — convert from m/s if needed
    const FVector V0 = LaunchRot.Vector() * SpeedMS;               // HINT: LaunchRot.Vector() * (SpeedMS * 100.f) or keep consistent if you chose cm

    // #TODO[4]: Gravity acceleration vector using helper above
    const FVector G = GravityAccel(GetWorld());               // HINT: GravityAccel(GetWorld())

    // ------------------------------------------------------------------------
    FVector Prev = Start;
    float   T = 0.f;
    float   Dist = 0.f;

    for (int32 i = 1; i <= SampleCount; ++i)
    {
        T += TimeStep;

        // Ballistic parametric position: S(t) = S0 + V0*t + 0.5 * G * t^2
        const FVector Pos = Start + V0 * T + 0.5f * G * (T * T);

        // Trace the segment Prev -> Pos. If it hits, stop the preview at the first impact.
        FHitResult Hit;
        if (SegmentTraceStop(Prev, Pos, Hit))
        {
            bHasImpact = true;
            ImpactPoint = Hit.ImpactPoint;
            Dist += FVector::Distance(Prev, Hit.ImpactPoint);
            ImpactDistance = Dist;

            // #TODO[5]: Visuals at impact:
            //   - Draw a line from Prev to Hit.ImpactPoint (PathColor, small lifetime = DrawInterval)
            //   - Draw a small sphere at Hit.ImpactPoint (e.g., radius ~12, lifetime = DrawInterval)
            // HINT nodes: DrawDebugLine(World, From, To, Color, /*bPersistentLines*/false, LifeTime, Depth, Thickness);
            //             DrawDebugSphere(World, Center, Radius, Segments, Color, false, LifeTime, Depth, Thickness);
            DrawDebugLine(GetWorld(), Prev, ImpactPoint, FColor::Red, false, DrawInterval, 0, LineThickness);
            const float Radius = 12.f;
            const int32 Segments = 5;
            DrawDebugSphere(GetWorld(), ImpactPoint, Radius, Segments, FColor::Green, false, DrawInterval, 0, LineThickness);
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