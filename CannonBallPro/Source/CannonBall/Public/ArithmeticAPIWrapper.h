#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ArithmeticAPIWrapper.generated.h"

UENUM(BlueprintType)
enum class EArithOp : uint8 { Add = 0, Sub = 1, Mul = 2, Div = 3 };

UENUM(BlueprintType)
enum class EExternalUnit : uint8 { Miles = 0, Feet = 1, Centimeters = 2 };

UCLASS()
class CANNONBALL_API UArithmeticAPIWrapper : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    // One-time loader; called automatically by the first API call
    UFUNCTION(BlueprintCallable, Category = "ArithmeticAPI")
    static bool EnsureLoaded();

    // Compute using a transient calculator (Create -> SetOperation -> Compute -> Destroy)
    UFUNCTION(BlueprintCallable, Category = "ArithmeticAPI")
    static double DLL_Compute(EArithOp Op, double A, double B);

    // Direct unit conversion (Miles/Feet/Centimeters)
    UFUNCTION(BlueprintCallable, Category = "ArithmeticAPI")
    static double DLL_ConvertUnits(double Value, EExternalUnit From, EExternalUnit To);
};