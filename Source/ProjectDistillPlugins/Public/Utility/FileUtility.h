// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "FileUtility.generated.h"

/**
 * 
 */
UCLASS()
class PROJECTDISTILLPLUGINS_API UFileUtility : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/**
	 * 获取自定义配置文件夹的完整路径（自动适配编辑器/运行时）
	 * @return 自定义配置文件夹的完整路径
	 * @remarks 编辑器下在：项目根目录/Config文件夹，运行时在：项目根目录/{项目名称}/Config文件夹下
	*/
	UFUNCTION(BlueprintPure, Category = "FileUtility")
	static FString GetConfigPath();

	/**
	 * 创建自定义配置文件
	 * @param ConfigFile 配置文件名或相对于内部定义的配置文件夹的路径
	 * @return 是否创建成功（如果文件已存在则返回true，如果拼接后的路径不标准，可能返回值不准确）
	 */
	UFUNCTION(BlueprintCallable, Category = "FileUtility")
	static bool CreateCustomConfigFile(const FString& ConfigFile);

private:
	/**
	 * 平台文件接口
	 */
	static IPlatformFile& PlatformFile;
};
