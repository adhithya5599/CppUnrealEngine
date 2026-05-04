// Source/CannonBall/CannonBall.Build.cs
using UnrealBuildTool;
using System.IO;

public class CannonBall : ModuleRules
{
    public CannonBall(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore",
            "PhysicsCore"
        });

        // ---- ArithmeticAPI (runtime DLL) ----
        if (Target.Platform == UnrealTargetPlatform.Win64)
        {
            string ThirdParty = Path.Combine(ModuleDirectory, "../ThirdParty/ArithmeticAPI/bin/Win64");
            string DllName = "ArithmeticAPI.dll";

            PublicDefinitions.Add("WITH_ARITH_API=1");
            PublicDelayLoadDLLs.Add(DllName);
            RuntimeDependencies.Add(Path.Combine("$(TargetOutputDir)", DllName),
                                    Path.Combine(ThirdParty, DllName));
        }
        else
        {
            PublicDefinitions.Add("WITH_ARITH_API=0");
        }
    }
}