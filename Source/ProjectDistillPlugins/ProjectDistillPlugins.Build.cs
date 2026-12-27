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
			"DeveloperSettings",
		});

		// 只在实现文件中使用：图片解码/纹理上传、Windows 窗口与 WMI 硬件查询。
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"ApplicationCore",
			"ImageWrapper",
			"MoviePlayer",
			"OpenSSL",
			"RHI",
			"RenderCore",
			"Slate",
			"SlateCore",
		});

		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			// advapi32: 注册表 MachineGuid；user32/kernel32: 窗口与鼠标输入；
			// wbemuuid/ole32/oleaut32: WMI COM 硬件序列号查询。
			PublicSystemLibraries.AddRange(new string[]
			{
				"advapi32.lib",
				"kernel32.lib",
				"ole32.lib",
				"oleaut32.lib",
				"user32.lib",
				"wbemuuid.lib",
			});
		}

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
