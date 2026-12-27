// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class ProjectDistillPlugins : ModuleRules
{
	public ProjectDistillPlugins(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
		});

		// 把项目 Config/ProjectConfig 下的运行时配置文件作为散文件（NonUFS）随包发布。
		// 配合 DefaultGame.ini 中 [Staging] 的 +DisallowedConfigFiles，避免这些文件被 UAT
		// 当作引擎配置先打进 pak，导致打包后无法直接修改。
		string ProjectConfigDir = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "..", "..", "Config", "ProjectConfig"));
		if (Directory.Exists(ProjectConfigDir))
		{
			RuntimeDependencies.Add(Path.Combine(ProjectConfigDir, "**"));
		}
	}
}
