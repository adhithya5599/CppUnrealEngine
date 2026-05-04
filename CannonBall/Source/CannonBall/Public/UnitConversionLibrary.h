#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UnitConversionLibrary.generated.h"

UENUM(BlueprintType) enum class EAngleUnit : uint8 
{ 
    Degrees, 
    Radians 
};

UENUM(BlueprintType) enum class ESpeedUnit : uint8 
{ 
    MetersPerSecond, 
    KilometersPerHour, 
    MilesPerHour 
};

UCLASS()
class CANNONBALL_API UUnitConversionLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure, Category="Units") 
    static float ToDegrees(float InValue, EAngleUnit Unit);
    UFUNCTION(BlueprintPure, Category="Units") 
    static float ToMetersPerSecond(float InValue, ESpeedUnit Unit);
};
