#include "UnitConversionLibrary.h"
#include "ArithmeticAPIWrapper.h"

float UUnitConversionLibrary::ToDegrees(float InValue, EAngleUnit Unit)
{
    return Unit == EAngleUnit::Radians ? FMath::RadiansToDegrees(InValue) : InValue;
}

static inline float MPH_To_MPS_WithDLL(float InValue)
{
#if WITH_ARITH_API
    // Use the external ArithmeticAPI to fetch the precise miles->centimeters factor,
    // then convert mph to m/s = (cm per mile -> m per mile) / (seconds per hour).
    if (UArithmeticAPIWrapper::EnsureLoaded())
    {
        const double CmPerMile = UArithmeticAPIWrapper::DLL_ConvertUnits(1.0, EExternalUnit::Miles, EExternalUnit::Centimeters); // #TODO (HINT): Ask the DLL for 1 mile in centimeters:

        if (FMath::IsFinite(CmPerMile) && CmPerMile > 0.0)
        {
            // #TODO:
            // if valid: convert cm -> m (divide by 100), then per hour -> per second (divide by 3600).
            const double MetersPerMile = CmPerMile / 100.0;
            const double MetersPerSecond = MetersPerMile / 3600.0;
            return static_cast<float>(InValue * MetersPerSecond);
        }
    }
#endif
    // Fallback if DLL missing or on non-Windows platforms
    return InValue * 0.44704f; // 1 mph = 0.44704 m/s
}

float UUnitConversionLibrary::ToMetersPerSecond(float InValue, ESpeedUnit Unit)
{
    switch (Unit)
    {
    case ESpeedUnit::KilometersPerHour:
        return InValue * (1000.f / 3600.f);   // kph -> m/s
    case ESpeedUnit::MilesPerHour:
        // #TODO (HINT): Return miles per hour to miles per second using DLL based function;
        return MPH_To_MPS_WithDLL(InValue);
    default:
        return InValue;                       // already m/s
    }
}