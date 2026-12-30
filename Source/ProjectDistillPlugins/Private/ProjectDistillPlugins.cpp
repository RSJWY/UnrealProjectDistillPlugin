// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProjectDistillPlugins.h"
#include "ALS_Macro.h"

#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Utility/ConfigUtility.h"
#include "Utility/FileUtility.h"

void FProjectDistillPluginsModule::StartupModule()
{
	EnsureConfigFile();
}

void FProjectDistillPluginsModule::ShutdownModule()
{
}

void FProjectDistillPluginsModule::EnsureConfigFile()
{
	const FString ConfigDir = FPaths::ConvertRelativePathToFull(UFileUtility::GetConfigPath());
	const FString ConfigFileName = UConfigUtility::GetDefaultConfigFileName();
	if (ConfigDir.IsEmpty() || ConfigFileName.IsEmpty())
	{
		JustLog(ELogSeverity::Error, FString(TEXT("Config Path or Config File Name is Empty")));
		return;
	}

	// 确保配置文件夹存在（如果不存在则创建目录树）
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	if (!PlatformFile.DirectoryExists(*ConfigDir))
	{
		if (!PlatformFile.CreateDirectoryTree(*ConfigDir))
		{
			JustLog(ELogSeverity::Error, FString::Printf(TEXT("Create Config Dir Failed: %s"), *ConfigDir));
			return;
		}
		JustLog(ELogSeverity::Info, FString::Printf(TEXT("Create Config Dir Success: %s"), *ConfigDir));
	}

	const FString FullConfigPath = FPaths::Combine(ConfigDir, ConfigFileName);

	// 检查默认配置文件是否存在，不存在则创建一个空文件（GConfig 写入时会补上内容）
	if (!PlatformFile.FileExists(*FullConfigPath))
	{
		if (FFileHelper::SaveStringToFile(FString(), *FullConfigPath))
		{
			JustLog(ELogSeverity::Info, FString::Printf(TEXT("Create Config File Success: %s"), *FullConfigPath));
		}
		else
		{
			JustLog(ELogSeverity::Error, FString::Printf(TEXT("Create Config File Failed: %s"), *FullConfigPath));
		}
	}
	else
	{
		JustLog(ELogSeverity::Info, FString::Printf(TEXT("Config File Exists: %s"), *FullConfigPath));
	}
}

IMPLEMENT_MODULE(FProjectDistillPluginsModule, ProjectDistillPlugins);
