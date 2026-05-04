using UnrealBuildTool;
using System.IO;
using System.Diagnostics;
using System;

public class CannonBall : ModuleRules
{
    public CannonBall(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] {
            "Core","CoreUObject","Engine","InputCore","UMG","Slate","SlateCore","PhysicsCore"
        });

        if (Target.Platform == UnrealTargetPlatform.Win64)
        {
            string ThirdPartyDir = Path.Combine(ModuleDirectory, "../ThirdParty/ArithmeticAPI/bin/Win64");
            string DllName = "ArithmeticAPI.dll";
            string DllPath = Path.Combine(ThirdPartyDir, DllName);
            if (File.Exists(DllPath))
            {
                PublicDefinitions.Add("WITH_ARITH_API=1");
                PublicDelayLoadDLLs.Add(DllName);
                // Copy DLL next to the built editor/game binary
                RuntimeDependencies.Add(Path.Combine("$(BinaryOutputDir)", DllName), DllPath);
            }
            else
            {
                PublicDefinitions.Add("WITH_ARITH_API=0"); // build without the DLL
            }
        }
        else
        {
            PublicDefinitions.Add("WITH_ARITH_API=0");
        }
    }
}