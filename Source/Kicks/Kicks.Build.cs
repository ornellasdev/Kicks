using UnrealBuildTool;

public class Kicks : ModuleRules
{
	public Kicks(ReadOnlyTargetRules Target) : base(Target)
	{
		var version = Target.Version;
		if (version.MajorVersion != 5 || version.MinorVersion != 9 || version.PatchVersion != 0)
		{
			throw new BuildException("KICKS requires Unreal Engine 5.9.0 Preview 2 (CL 60738873).");
		}

		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"HTTP",
			"Json",
			"JsonUtilities",
			"UMG"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"ApplicationCore"
		});
	}
}
