// Fill out your copyright notice in the Description page of Project Settings.


#include "Utility/FileUtility.h"
#include "ALS_Macro.h"

#include "ProjectDistillPlugins.h"
#include "Utility/ConfigUtility.h"
// 平台文件接口初始化
IPlatformFile& UFileUtility::PlatformFile = FPlatformFileManager::Get().GetPlatformFile();

FString UFileUtility::GetConfigPath()
{
	FString ConfigDir;
#if WITH_EDITOR
	// 编辑器模式下使用项目源码的 Config 目录
	//ConfigDir = FPaths::ProjectConfigDir();
	ConfigDir=FPaths::Combine(FPaths::ProjectConfigDir(), TEXT("ProjectConfig/"));
#else
	// 运行时使用安装目录的 Config 目录
	ConfigDir = FPaths::Combine(FPaths::ProjectDir(), TEXT("Config/ProjectConfig/"));
#endif
	
	return ConfigDir;
}


bool UFileUtility::CreateCustomConfigFile(const FString& ConfigPath)
{
	FString FinalConfigPath = ConfigPath;
	if (FPaths::GetExtension(FinalConfigPath).IsEmpty())
	{
		FinalConfigPath += TEXT(".ini");
	}

	//拼接完整配置文件路径
	const FString FullConfigPath = FPaths::Combine(GetConfigPath(), FinalConfigPath);
	//提取配置文件文件夹
	const FString DirTreePath = FPaths::GetPath(FullConfigPath);
	//检查文件夹是否存在
	if (!PlatformFile.DirectoryExists(*DirTreePath))
	{
		if (PlatformFile.CreateDirectoryTree(*DirTreePath))
		{
			JustLog(ELogSeverity::Info, FString::Printf(TEXT("Create Config DirTree Success: %s"), *DirTreePath));
		}
		else
		{
			JustLog(ELogSeverity::Error, FString::Printf(TEXT("Create Config DirTree Failed: %s"), *DirTreePath));
			return false;
		}
	}
	// 检查配置文件是否存在，不存在则创建
	if (!PlatformFile.FileExists(*FullConfigPath))
	{
		// 可以写入默认配置内容，这里示例写入空内容
		const FString DefaultContent = TEXT("");
		if (FFileHelper::SaveStringToFile(DefaultContent, *FullConfigPath))
		{
			JustLog(ELogSeverity::Info, FString::Printf(TEXT("Create Config File Success: %s"), *FullConfigPath));
			return true;
		}
		else
		{
			JustLog(ELogSeverity::Error, FString::Printf(TEXT("Create Config File Failed: %s"), *FullConfigPath));
			return false;
		}
	}
	else
	{
		JustLog(ELogSeverity::Info, FString::Printf(TEXT("Config File Exists: %s"), *FullConfigPath));
		return true;
	}
}
