#include "ArithmeticAPIWrapper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"

#if WITH_ARITH_API

// ---- C API typedefs (match your DLL header) ----
typedef void* (*PFN_CreateCalculator)();
typedef void    (*PFN_DestroyCalculator)(void*);
typedef void    (*PFN_SetOperation)(void*, int);
typedef int     (*PFN_GetOperation)(void*);
typedef void    (*PFN_SetName)(void*, const char*);
typedef int     (*PFN_GetName)(void*, char*, int);
typedef double  (*PFN_Compute)(void*, double, double);
typedef double  (*PFN_ConvertUnits)(double, int, int);

static void* GArithHandle = nullptr;
static PFN_CreateCalculator    pCreate = nullptr;
static PFN_DestroyCalculator   pDestroy = nullptr;
static PFN_SetOperation        pSetOp = nullptr;
static PFN_Compute             pCompute = nullptr;
static PFN_ConvertUnits        pConvertUnits = nullptr;

static bool LoadLib()
{
    if (GArithHandle) return true;

    const FString DllName = TEXT("ArithmeticAPI.dll");

    // 1) Try LoadedModules (Binaries folder)
    FString FullPath = FPaths::Combine(FPaths::ProjectDir(), TEXT("Binaries/Win64"), DllName);
    if (!FPaths::FileExists(FullPath))
    {
        // 2) Also try next to the target output (editor)
        FullPath = DllName; // let the OS search PATH / loaded dir
    }

    GArithHandle = FPlatformProcess::GetDllHandle(*FullPath);
    if (!GArithHandle) return false;

    auto Bind = [](auto& Fn, const TCHAR* Name)
        {
            Fn = reinterpret_cast<std::remove_reference_t<decltype(Fn)>>(
                FPlatformProcess::GetDllExport(GArithHandle, Name));
            return Fn != nullptr;
        };

    bool ok = true;
    // #TODO (HINT): Bind all required exports. Each line should be:
    // ok &= Bind(<fnptr>, TEXT("<ExportName>"));
    // Export names you must bind (exact strings):
    //  - "CreateCalculator" -> pCreate
    //  - "DestroyCalculator" -> pDestroy
    //  - "SetOperation" -> pSetOp
    //  - "Compute" -> pCompute
    //  - "ConvertUnits" -> pConvertUnits
    // Combine using &= so `ok` is false if any bind fails.
    ok &= Bind(pCreate,       TEXT("CreateCalculator"));
    ok &= Bind(pDestroy,      TEXT("DestroyCalculator"));
    ok &= Bind(pSetOp,        TEXT("SetOperation"));
    ok &= Bind(pCompute,      TEXT("Compute"));
    ok &= Bind(pConvertUnits, TEXT("ConvertUnits"));
    if (!ok)
    {
        FPlatformProcess::FreeDllHandle(GArithHandle);
        GArithHandle = nullptr;
    }
    return ok;
}

#endif // WITH_ARITH_API

bool UArithmeticAPIWrapper::EnsureLoaded()
{
#if WITH_ARITH_API
    return LoadLib();
#else
    return false;
#endif
}

double UArithmeticAPIWrapper::DLL_Compute(EArithOp Op, double A, double B)
{
#if WITH_ARITH_API
    if (!LoadLib()) return NAN;
    void* H = pCreate ? pCreate() : nullptr;
    if (!H || !pSetOp || !pCompute || !pDestroy) return NAN;

    pSetOp(H, static_cast<int>(Op));
    double R = pCompute(H, A, B);
    pDestroy(H);
    return R;
#else
    return NAN;
#endif
}

double UArithmeticAPIWrapper::DLL_ConvertUnits(double Value, EExternalUnit From, EExternalUnit To)
{
#if WITH_ARITH_API
    if (!LoadLib() || !pConvertUnits) return NAN;
    //#TODO (HINT): Call through the function pointer and return:
    // return pConvertUnits(Value, static_cast<int>(From), static_cast<int>(To));
    return pConvertUnits(Value, static_cast<int>(From), static_cast<int>(To));
    
#else
    return NAN;
#endif
}