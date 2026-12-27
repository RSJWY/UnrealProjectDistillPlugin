// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NetworkUtility.generated.h"

/**
 * 网络工具库。
 */
UCLASS()
class PROJECTDISTILLPLUGINS_API UNetworkUtility : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * 检查字符串是否为规范的 HTTP(S) URL。
	 *
	 * 校验规则：
	 * 1. 必须以 http:// 或 https:// 开头（协议名不区分大小写）；
	 * 2. 协议后必须有有效主机名，可带端口（1-65535）；
	 * 3. 支持 localhost、IPv4 和方括号包裹的 IPv6；
	 * 4. 可带路径、查询串或片段，结尾斜杠不影响结果。
	 *
	 * @param URL 需要检查的 URL 字符串
	 * @return URL 合法返回 true，否则返回 false
	 */
	UFUNCTION(BlueprintPure, Category = "Network Utilities")
	static bool IsValidWebURL(const FString& URL);
};
