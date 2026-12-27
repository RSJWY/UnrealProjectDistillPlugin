#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ConfigUtility.generated.h"

/** 
 * 定义执行结果枚举
 * 在蓝图中这将变成两个执行引脚：Found 和 NotFound 
 */
UENUM(BlueprintType)
enum class EConfigOutcome : uint8
{
	Found,
	NotFound
};

/**
 * 配置文件工具库 (ConfigUtility)
 */
UCLASS()
class PROJECTDISTILLPLUGINS_API UConfigUtility : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	// ========================================================================
	// 系统与路径管理 (System)
	// ========================================================================

	/** 获取默认的配置文件名 (ProjectConfig.ini) */
	UFUNCTION(BlueprintPure, Category = "ConfigUtility|System")
	static const FString& GetDefaultConfigFileName();

	/** 标准化路径：补全路径并处理分隔符 */
	UFUNCTION(BlueprintPure, Category = "ConfigUtility|System")
	static FString NormalizeConfigPath(const FString& ConfigFile);

	/** 强制刷新内存配置到磁盘 */
	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|System")
	static void FlushConfig(const FString& ConfigFile);

	/** 设置写入时是否自动刷新到磁盘 */
	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|System")
	static void SetFlushOnWrite(bool bFlush = true);

	// ========================================================================
	// 1. 读取函数 - 指定路径 (Custom Path + Default Value)
	// 找不到 Key 时返回 Default 值
	// ========================================================================

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Custom Path)", Meta = (DisplayName = "Get Config String"))
	static FString GetConfigString(const FString& ConfigPath, const FString& Section, const FString& Key, FString Default = "");

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Custom Path)", Meta = (DisplayName = "Get Config Int"))
	static int32 GetConfigInt(const FString& ConfigPath, const FString& Section, const FString& Key, int32 Default = 0);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Custom Path)", Meta = (DisplayName = "Get Config Float"))
	static float GetConfigFloat(const FString& ConfigPath, const FString& Section, const FString& Key, float Default = 0.0f);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Custom Path)", Meta = (DisplayName = "Get Config Bool"))
	static bool GetConfigBool(const FString& ConfigPath, const FString& Section, const FString& Key, bool Default = false);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Custom Path)", Meta = (DisplayName = "Get Config Vector", AutoCreateRefTerm = "Default"))
	static FVector GetConfigVector(const FString& ConfigPath, const FString& Section, const FString& Key, FVector Default = FVector::ZeroVector);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Custom Path)", Meta = (DisplayName = "Get Config Rotator", AutoCreateRefTerm = "Default"))
	static FRotator GetConfigRotator(const FString& ConfigPath, const FString& Section, const FString& Key, FRotator Default = FRotator::ZeroRotator);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Custom Path)", Meta = (DisplayName = "Get Config Color", AutoCreateRefTerm = "Default"))
	static FColor GetConfigColor(const FString& ConfigPath, const FString& Section, const FString& Key, FColor Default = FColor::Black);

	// Standard Array: Key=A \n Key=B
	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Custom Path)", Meta = (DisplayName = "Get Config Array"))
	static TArray<FString> GetConfigArray(const FString& ConfigPath, const FString& Section, const FString& Key);

	// Single Line Array: Key=(A,B)
	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Custom Path)", Meta = (DisplayName = "Get Config Single Line Array"))
	static TArray<FString> GetConfigSingleLineArray(const FString& ConfigPath, const FString& Section, const FString& Key);
	// ========================================================================
	// 2. 读取函数 - 默认路径 (Default Path + Default Value)
	// 使用 ProjectConfig.ini，找不到 Key 时返回 Default 值
	// ========================================================================

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Default Path)", Meta = (DisplayName = "Get Default Config String"))
	static FString GetDefaultConfigString(const FString& Section, const FString& Key, FString Default = "");

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Default Path)", Meta = (DisplayName = "Get Default Config Int"))
	static int32 GetDefaultConfigInt(const FString& Section, const FString& Key, int32 Default = 0);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Default Path)", Meta = (DisplayName = "Get Default Config Float"))
	static float GetDefaultConfigFloat(const FString& Section, const FString& Key, float Default = 0.0f);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Default Path)", Meta = (DisplayName = "Get Default Config Bool"))
	static bool GetDefaultConfigBool(const FString& Section, const FString& Key, bool Default = false);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Default Path)", Meta = (DisplayName = "Get Default Config Vector", AutoCreateRefTerm = "Default"))
	static FVector GetDefaultConfigVector(const FString& Section, const FString& Key, FVector Default = FVector::ZeroVector);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Default Path)", Meta = (DisplayName = "Get Default Config Rotator", AutoCreateRefTerm = "Default"))
	static FRotator GetDefaultConfigRotator(const FString& Section, const FString& Key, FRotator Default = FRotator::ZeroRotator);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Default Path)", Meta = (DisplayName = "Get Default Config Color", AutoCreateRefTerm = "Default"))
	static FColor GetDefaultConfigColor(const FString& Section, const FString& Key, FColor Default = FColor::Black);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Default Path)", Meta = (DisplayName = "Get Default Config Array"))
	static TArray<FString> GetDefaultConfigArray(const FString& Section, const FString& Key);

	UFUNCTION(BlueprintPure, Category = "ConfigUtility|Get (Default Path)", Meta = (DisplayName = "Get Default Config Single Line Array"))
	static TArray<FString> GetDefaultConfigSingleLineArray(const FString& Section, const FString& Key);
	// ========================================================================
	// 3. 尝试读取 - 指定路径 (Custom Path + Check Exists)
	// 具有两个执行引脚：Found / NotFound。不接受 Default 值。
	// ========================================================================

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Custom Path)", Meta = (DisplayName = "Try Get Config String", ExpandEnumAsExecs = "Outcome"))
	static void TryGetConfigString(const FString& ConfigPath, const FString& Section, const FString& Key, FString& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Custom Path)", Meta = (DisplayName = "Try Get Config Int", ExpandEnumAsExecs = "Outcome"))
	static void TryGetConfigInt(const FString& ConfigPath, const FString& Section, const FString& Key, int32& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Custom Path)", Meta = (DisplayName = "Try Get Config Float", ExpandEnumAsExecs = "Outcome"))
	static void TryGetConfigFloat(const FString& ConfigPath, const FString& Section, const FString& Key, float& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Custom Path)", Meta = (DisplayName = "Try Get Config Bool", ExpandEnumAsExecs = "Outcome"))
	static void TryGetConfigBool(const FString& ConfigPath, const FString& Section, const FString& Key, bool& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Custom Path)", Meta = (DisplayName = "Try Get Config Vector", ExpandEnumAsExecs = "Outcome"))
	static void TryGetConfigVector(const FString& ConfigPath, const FString& Section, const FString& Key, FVector& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Custom Path)", Meta = (DisplayName = "Try Get Config Rotator", ExpandEnumAsExecs = "Outcome"))
	static void TryGetConfigRotator(const FString& ConfigPath, const FString& Section, const FString& Key, FRotator& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Custom Path)", Meta = (DisplayName = "Try Get Config Color", ExpandEnumAsExecs = "Outcome"))
	static void TryGetConfigColor(const FString& ConfigPath, const FString& Section, const FString& Key, FColor& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Custom Path)", Meta = (DisplayName = "Try Get Config Array", ExpandEnumAsExecs = "Outcome"))
	static void TryGetConfigArray(const FString& ConfigPath, const FString& Section, const FString& Key, TArray<FString>& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Custom Path)", Meta = (DisplayName = "Try Get Config Single Line Array", ExpandEnumAsExecs = "Outcome"))
	static void TryGetConfigSingleLineArray(const FString& ConfigPath, const FString& Section, const FString& Key, TArray<FString>& OutValue, EConfigOutcome& Outcome);
	// ========================================================================
	// 4. 尝试读取 - 默认路径 (Default Path + Check Exists)
	// 使用 ProjectConfig.ini。具有两个执行引脚：Found / NotFound。
	// ========================================================================

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Default Path)", Meta = (DisplayName = "Try Get Default Config String", ExpandEnumAsExecs = "Outcome"))
	static void TryGetDefaultConfigString(const FString& Section, const FString& Key, FString& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Default Path)", Meta = (DisplayName = "Try Get Default Config Int", ExpandEnumAsExecs = "Outcome"))
	static void TryGetDefaultConfigInt(const FString& Section, const FString& Key, int32& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Default Path)", Meta = (DisplayName = "Try Get Default Config Float", ExpandEnumAsExecs = "Outcome"))
	static void TryGetDefaultConfigFloat(const FString& Section, const FString& Key, float& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Default Path)", Meta = (DisplayName = "Try Get Default Config Bool", ExpandEnumAsExecs = "Outcome"))
	static void TryGetDefaultConfigBool(const FString& Section, const FString& Key, bool& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Default Path)", Meta = (DisplayName = "Try Get Default Config Vector", ExpandEnumAsExecs = "Outcome"))
	static void TryGetDefaultConfigVector(const FString& Section, const FString& Key, FVector& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Default Path)", Meta = (DisplayName = "Try Get Default Config Rotator", ExpandEnumAsExecs = "Outcome"))
	static void TryGetDefaultConfigRotator(const FString& Section, const FString& Key, FRotator& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Default Path)", Meta = (DisplayName = "Try Get Default Config Color", ExpandEnumAsExecs = "Outcome"))
	static void TryGetDefaultConfigColor(const FString& Section, const FString& Key, FColor& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Default Path)", Meta = (DisplayName = "Try Get Default Config Array", ExpandEnumAsExecs = "Outcome"))
	static void TryGetDefaultConfigArray(const FString& Section, const FString& Key, TArray<FString>& OutValue, EConfigOutcome& Outcome);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Check (Default Path)", Meta = (DisplayName = "Try Get Default Config Single Line Array", ExpandEnumAsExecs = "Outcome"))
	static void TryGetDefaultConfigSingleLineArray(const FString& Section, const FString& Key, TArray<FString>& OutValue, EConfigOutcome& Outcome);
	// ========================================================================
	// 写入函数 (Setters)
	// ========================================================================

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Custom Path)", Meta = (DisplayName = "Set Config String"))
	static void SetConfigString(const FString& ConfigPath, const FString& Section, const FString& Key, const FString& Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Custom Path)", Meta = (DisplayName = "Set Config Int"))
	static void SetConfigInt(const FString& ConfigPath, const FString& Section, const FString& Key, int32 Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Custom Path)", Meta = (DisplayName = "Set Config Float"))
	static void SetConfigFloat(const FString& ConfigPath, const FString& Section, const FString& Key, float Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Custom Path)", Meta = (DisplayName = "Set Config Bool"))
	static void SetConfigBool(const FString& ConfigPath, const FString& Section, const FString& Key, bool Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Custom Path)", Meta = (DisplayName = "Set Config Vector", AutoCreateRefTerm = "Value"))
	static void SetConfigVector(const FString& ConfigPath, const FString& Section, const FString& Key, const FVector& Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Custom Path)", Meta = (DisplayName = "Set Config Rotator", AutoCreateRefTerm = "Value"))
	static void SetConfigRotator(const FString& ConfigPath, const FString& Section, const FString& Key, const FRotator& Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Custom Path)", Meta = (DisplayName = "Set Config Color", AutoCreateRefTerm = "Value"))
	static void SetConfigColor(const FString& ConfigPath, const FString& Section, const FString& Key, const FColor& Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Custom Path)", Meta = (DisplayName = "Set Config Array", AutoCreateRefTerm = "Value"))
	static void SetConfigArray(const FString& ConfigPath, const FString& Section, const FString& Key, const TArray<FString>& Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Custom Path)", Meta = (DisplayName = "Set Config Single Line Array", AutoCreateRefTerm = "Value"))
	static void SetConfigSingleLineArray(const FString& ConfigPath, const FString& Section, const FString& Key, const TArray<FString>& Value);

	// ========================================================================
	// 写入函数 - 默认路径 (Setters - Default Path)
	// ========================================================================

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Default Path)", Meta = (DisplayName = "Set Default Config String"))
	static void SetDefaultConfigString(const FString& Section, const FString& Key, const FString& Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Default Path)", Meta = (DisplayName = "Set Default Config Int"))
	static void SetDefaultConfigInt(const FString& Section, const FString& Key, int32 Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Default Path)", Meta = (DisplayName = "Set Default Config Float"))
	static void SetDefaultConfigFloat(const FString& Section, const FString& Key, float Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Default Path)", Meta = (DisplayName = "Set Default Config Bool"))
	static void SetDefaultConfigBool(const FString& Section, const FString& Key, bool Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Default Path)", Meta = (DisplayName = "Set Default Config Vector", AutoCreateRefTerm = "Value"))
	static void SetDefaultConfigVector(const FString& Section, const FString& Key, const FVector& Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Default Path)", Meta = (DisplayName = "Set Default Config Rotator", AutoCreateRefTerm = "Value"))
	static void SetDefaultConfigRotator(const FString& Section, const FString& Key, const FRotator& Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Default Path)", Meta = (DisplayName = "Set Default Config Color", AutoCreateRefTerm = "Value"))
	static void SetDefaultConfigColor(const FString& Section, const FString& Key, const FColor& Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Default Path)", Meta = (DisplayName = "Set Default Config Array", AutoCreateRefTerm = "Value"))
	static void SetDefaultConfigArray(const FString& Section, const FString& Key, const TArray<FString>& Value);

	UFUNCTION(BlueprintCallable, Category = "ConfigUtility|Set (Default Path)", Meta = (DisplayName = "Set Default Config Single Line Array", AutoCreateRefTerm = "Value"))
	static void SetDefaultConfigSingleLineArray(const FString& Section, const FString& Key, const TArray<FString>& Value);
private:
	// ========================================================================
	// 私有成员模板 (Internal Helpers)
	// ========================================================================

	/** 基础读取：返回 bool，用于 GetWithDefault 实现 */
	template <typename T, typename Func>
	static bool Internal_TryGet(const FString& Path, const FString& Section, const FString& Key, T& OutValue, Func GetFunc);

	/** 枚举读取：设置 Outcome 引用，用于蓝图节点实现 */
	template <typename T, typename Func>
	static void Internal_TryGet_Enum(const FString& Path, const FString& Section, const FString& Key, T& OutValue, EConfigOutcome& Outcome, Func GetFunc);

	/** 基础写入 */
	template <typename T, typename Func>
	static void Internal_Set(const FString& Path, const FString& Section, const FString& Key, const T& Value, Func SetFunc);

	/**
	 * 写入前准备目标配置文件：
	 *  1. 确保文件及其所在目录存在（GConfig->Flush 不会为尚不存在的路径创建文件）；
	 *  2. 让 GConfig 以“可保存”的方式载入该文件（UE 5.9 中 GConfig->Find 懒加载的外部 ini 会被标记为 NoSave，
	 *     直接 Set + Flush 不会落盘，必须通过 GConfig->LoadFile 建立可保存的配置分支）。
	 */
	static bool PrepareConfigFileForWrite(const FString& NormalizedPath);

	static const FString DefaultConfigFileName;
	static bool bAutoFlush;
};
