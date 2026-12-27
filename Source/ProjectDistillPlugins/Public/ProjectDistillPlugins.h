// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

DECLARE_LOG_CATEGORY_EXTERN(LogProjectDistillPlugins, Log, All);

/**
 * ProjectDistillPlugins 模块入口。
 * 模块加载（PostEngineInit）时确保运行时配置目录与默认配置文件存在。
 */
class FProjectDistillPluginsModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	/** 确保配置目录和默认配置文件 ProjectConfig.ini 存在，缺失时创建。 */
	void EnsureConfigFile();
};
