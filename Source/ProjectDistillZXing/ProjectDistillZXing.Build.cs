// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System;
using System.IO;

public class ProjectDistillZXing : ModuleRules
{
	public ProjectDistillZXing(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		// ZXing-C++ 需要 C++20 和异常；因此把二维码生成放在独立模块中，
		// 不要把这些选项带到 ProjectDistillPlugins 主模块。
		CppStandard = CppStandardVersion.Cpp20;
		bEnableExceptions = true;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
			}
		);

		PrivateDependencyModuleNames.Add("ALS");

		// 第三方库位于本插件 Source/ThirdParty/ZXing。
		string ThirdPartyPath = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "ThirdParty"));
		string ZXingIncludePath = Path.Combine(ThirdPartyPath, "ZXing", "include");
		string ZXingLibPath = Path.Combine(ThirdPartyPath, "ZXing", "lib", "Win64", "ZXing.lib");

		if (!Directory.Exists(ZXingIncludePath))
		{
			throw new BuildException("ZXing include path not found: " + ZXingIncludePath);
		}

		PublicSystemIncludePaths.Add(ZXingIncludePath);

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			if (!File.Exists(ZXingLibPath))
			{
				throw new BuildException("ZXing library not found: " + ZXingLibPath);
			}

			PublicAdditionalLibraries.Add(ZXingLibPath);
		}
	}
}
