// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProjectDistillPlugins.h"

#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Utility/ConfigUtility.h"
#include "Utility/FileUtility.h"

DEFINE_LOG_CATEGORY(LogProjectDistillPlugins);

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
		UE_LOG(LogProjectDistillPlugins, Error, TEXT("Config Path or Config File Name is Empty"));
		return;
	}

	// 确保配置文件夹存在（如果不存在则创建目录树）
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	if (!PlatformFile.DirectoryExists(*ConfigDir))
	{
		if (!PlatformFile.CreateDirectoryTree(*ConfigDir))
		{
			UE_LOG(LogProjectDistillPlugins, Error, TEXT("Create Config Dir Failed: %s"), *ConfigDir);
			return;
		}
		UE_LOG(LogProjectDistillPlugins, Log, TEXT("Create Config Dir Success: %s"), *ConfigDir);
	}

	const FString FullConfigPath = FPaths::Combine(ConfigDir, ConfigFileName);

	// 检查默认配置文件是否存在，不存在则创建一个空文件（GConfig 写入时会补上内容）
	if (!PlatformFile.FileExists(*FullConfigPath))
	{
		if (FFileHelper::SaveStringToFile(FString(), *FullConfigPath))
		{
			UE_LOG(LogProjectDistillPlugins, Log, TEXT("Create Config File Success: %s"), *FullConfigPath);
		}
		else
		{
			UE_LOG(LogProjectDistillPlugins, Error, TEXT("Create Config File Failed: %s"), *FullConfigPath);
		}
	}
	else
	{
		UE_LOG(LogProjectDistillPlugins, Log, TEXT("Config File Exists: %s"), *FullConfigPath);
	}
}

IMPLEMENT_MODULE(FProjectDistillPluginsModule, ProjectDistillPlugins);
