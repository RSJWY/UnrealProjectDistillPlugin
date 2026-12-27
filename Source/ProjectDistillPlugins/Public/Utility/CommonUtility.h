// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Engine/Texture2D.h"
#include "Engine/Texture2DDynamic.h"
#include "CommonUtility.generated.h"

/**
 * 通用工具库。
 *
 * 包含编辑器状态判断、文本读取、硬件标识读取、字节/十六进制转换和图片字节转纹理。
 * 其中硬件标识读取不包含任何授权校验逻辑。
 */
UCLASS()
class PROJECTDISTILLPLUGINS_API UCommonUtility : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * 检查当前是否在编辑器模式下运行。
	 * @return 是否编辑器模式
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "Is Editor Mode"), Category = "CommonUtility")
	static bool IsEditorMode();

	/**
	 * 从项目的 Config 目录读取文本文件。
	 * @param Path 相对于 <项目>/Config/ 的路径
	 * @return 文件内容；读取失败时返回空字符串
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "Read Text"), Category = "CommonUtility")
	static FString ReadText(FString Path);

	/**
	 * 获取 Windows 平台当前网卡的 MAC 地址。
	 * @return 形如 "AA:BB:CC:DD:EE:FF" 的字符串；获取失败时返回提示文本
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "Get Mac Address Info"), Category = "CommonUtility")
	static FString GetMacAddressInfo();

	/**
	 * 获取 BIOS 序列号（沿用旧节点的 "BOIS" 拼写）。
	 * @return BIOS 序列号；读取失败时返回空字符串
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "Get BOIS Info"), Category = "CommonUtility")
	static FString GetBOISInfo();

	/**
	 * 获取主板序列号。
	 * @return 主板序列号；读取失败时返回空字符串
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "Get BaseBoard Info"), Category = "CommonUtility")
	static FString GetBaseBoardInfo();

	/**
	 * 获取系统唯一标识符 (Windows MachineGuid)。
	 * 优先读取注册表，失败时回退到 FPlatformMisc::GetDeviceId。
	 * @return 系统 GUID 字符串
	 */
	UFUNCTION(BlueprintCallable, Category = "CommonUtility|Hardware")
	static FString GetSystemMachineGuid();

	/**
	 * 获取当前机器的硬件特征码。
	 * 组合 MachineGuid + CPU 信息 + C 盘卷序列号 + 固定盐值并进行 SHA-256 哈希。
	 * @return 16 位大写十六进制字符串
	 */
	UFUNCTION(BlueprintCallable, Category = "CommonUtility|Hardware")
	static FString GetMachineCode();

	/**
	 * 将 UTF-8 字节数组片段转换为字符串。
	 * @param ByteArray 源字节数据
	 * @param Index 起始下标
	 * @param Length 最大读取长度
	 * @return 解码后的字符串
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "As String"), Category = "CommonUtility")
	static FString BytesToStringUtf8(const TArray<uint8>& ByteArray, int32 Index = 0, int32 Length = 0x7FFFFFFF);

	/**
	 * 将字符串转换为 UTF-8 字节数组。
	 * @param String 源字符串
	 * @return UTF-8 字节数据
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "As Bytes"), Category = "CommonUtility")
	static TArray<uint8> StringToBytesUtf8(const FString& String);

	/**
	 * 将字节数组片段转换为十六进制字符串。
	 * @param ByteArray 源字节数据
	 * @param AddSpaces 是否在字节之间插入空格
	 * @param Index 起始下标
	 * @param Length 最大读取长度
	 * @return 十六进制字符串
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "BytesToHex"), Category = "CommonUtility")
	static FString BytesToHex(const TArray<uint8>& ByteArray, const bool AddSpaces, int32 Index, int32 Length);

	/**
	 * 将十六进制字符串转换为字节数组。
	 * @param Hex 十六进制字符串，允许包含空格
	 * @return 字节数组；输入为空或包含非法字符时返回空数组
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "HexToBytes"), Category = "CommonUtility")
	static TArray<uint8> HexToBytes(const FString& Hex);

	/**
	 * 将十六进制字符串转换为整数。
	 * @param Hex 十六进制字符串，允许包含空格和可选的 0x 前缀
	 * @return 转换后的整数；输入为空或非法时返回 -1
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "HexToInt"), Category = "CommonUtility")
	static int32 HexToInt(const FString& Hex);

	/**
	 * 从图片字节数组创建动态纹理。
	 * @param ImageData 图片数据字节数组
	 * @return 创建的动态纹理对象；失败时返回 nullptr
	 * @note 必须在游戏线程调用
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "Create Dynamic From Bytes"), Category = "CommonUtility")
	static UTexture2DDynamic* CreateTextureFromBytes(const TArray<uint8>& ImageData);

	/**
	 * 从图片字节数组创建 Texture2D。
	 * @param ImageData 图片数据字节数组
	 * @return 创建的纹理对象；失败时返回 nullptr
	 * @note 必须在游戏线程调用
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "Convert Bytes To Texture2D"), Category = "CommonUtility")
	static UTexture2D* ConvertBytesToTexture2D(const TArray<uint8>& ImageData);
};
