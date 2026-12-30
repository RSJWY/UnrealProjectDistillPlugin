#include "Utility/ConfigUtility.h"
#include "ALS_Macro.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "ProjectDistillPlugins.h"
#include "Utility/FileUtility.h"

// 静态变量初始化
const FString UConfigUtility::DefaultConfigFileName = TEXT("ProjectConfig.ini");
bool UConfigUtility::bAutoFlush = true; 

// ========================================================================
// 私有成员模板实现
// ========================================================================

template <typename T, typename Func>
bool UConfigUtility::Internal_TryGet(const FString& Path, const FString& Section, const FString& Key, T& OutValue, Func GetFunc)
{
	// 1. 检查 GConfig（关键路径，避免静默失败）
	if (!GConfig)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[ConfigUtility][Internal_TryGet]: GConfig is null")));
		return false;
	}

	// 2. 参数校验
	if (Path.IsEmpty() || Section.IsEmpty() || Key.IsEmpty())
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[ConfigUtility][Internal_TryGet]: Invalid Parameters. Path:[%s], Section:[%s], Key:[%s]"), *Path, *Section, *Key));
		return false;
	}

	// 3. 路径处理与文件检查
	const FString SafePath = NormalizeConfigPath(Path);
	if (!FPaths::FileExists(SafePath))
	{
		// 文件不存在时直接返回 false，不记录 Warning，避免 TryGet 系列函数产生噪音
		return false;
	}

	// 4. 执行读取
	return (GConfig->*GetFunc)(*Section, *Key, OutValue, SafePath); 
}

template <typename T, typename Func>
void UConfigUtility::Internal_TryGet_Enum(const FString& Path, const FString& Section, const FString& Key, T& OutValue, EConfigOutcome& Outcome, Func GetFunc)
{
	bool bSuccess = Internal_TryGet(Path, Section, Key, OutValue, GetFunc);
	Outcome = bSuccess ? EConfigOutcome::Found : EConfigOutcome::NotFound;
}

template <typename T, typename Func>
void UConfigUtility::Internal_Set(const FString& Path, const FString& Section, const FString& Key, const T& Value, Func SetFunc)
{
	// 关键路径：写入前检查 GConfig
	if (!GConfig)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[ConfigUtility][Internal_Set]: GConfig is null, write aborted")));
		return;
	}
	if (Path.IsEmpty() || Section.IsEmpty() || Key.IsEmpty())
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[ConfigUtility][Internal_Set]: Invalid Parameters. Path:[%s], Section:[%s], Key:[%s]"), *Path, *Section, *Key));
		return;
	}

	const FString SafePath = NormalizeConfigPath(Path);
	if (!PrepareConfigFileForWrite(SafePath))
	{
		return;
	}

	// 执行写入
	(GConfig->*SetFunc)(*Section, *Key, Value, SafePath);
	
	// 自动刷新
	if (bAutoFlush)
	{
		GConfig->Flush(false, *SafePath);
	}
}

bool UConfigUtility::PrepareConfigFileForWrite(const FString& NormalizedPath)
{
	if (!FPaths::FileExists(NormalizedPath))
	{
		const FString Directory = FPaths::GetPath(NormalizedPath);
		IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
		if (!PlatformFile.DirectoryExists(*Directory) && !PlatformFile.CreateDirectoryTree(*Directory))
		{
			JustLog(ELogSeverity::Error, FString::Printf(TEXT("[ConfigUtility] Failed to create config directory: %s"), *Directory));
			return false;
		}

		if (!FFileHelper::SaveStringToFile(FString(), *NormalizedPath))
		{
			JustLog(ELogSeverity::Error, FString::Printf(TEXT("[ConfigUtility] Failed to create config file: %s"), *NormalizedPath));
			return false;
		}

		JustLog(ELogSeverity::Info, FString::Printf(TEXT("[ConfigUtility] Created new config file: %s"), *NormalizedPath));
	}

	// UE 5.9：通过 GConfig->Find 懒加载的外部 ini 会被标记为 NoSave，之后的 Set/Flush 只会改内存、不落盘。
	// 这里用 LoadFile 显式建立可保存的配置分支；已经是可保存状态时不要重复 LoadFile，否则会丢掉尚未 Flush 的写入。
	FConfigFile* Existing = GConfig->FindConfigFile(NormalizedPath);
	if (Existing == nullptr || Existing->NoSave)
	{
		GConfig->LoadFile(NormalizedPath);
	}
	return true;
}

// ========================================================================
// 系统函数实现
// ========================================================================

const FString& UConfigUtility::GetDefaultConfigFileName()
{
	return DefaultConfigFileName;
}

FString UConfigUtility::NormalizeConfigPath(const FString& ConfigFile)
{
	if (ConfigFile.IsEmpty())
	{
		JustLog(ELogSeverity::Warning, FString(TEXT("[ConfigUtility][NormalizeConfigPath]: Received empty ConfigFile")));
		return FString();
	}

	FString FinalPath = ConfigFile;

	// 自动补全 .ini 后缀 (如果未指定后缀)
	if (FPaths::GetExtension(FinalPath).IsEmpty())
	{
		FinalPath += TEXT(".ini");
	}

	// 如果是相对路径，则视为基于 UFileUtility::GetConfigPath() 的相对路径
	if (FPaths::IsRelative(FinalPath))
	{
		FinalPath = FPaths::Combine(UFileUtility::GetConfigPath(), FinalPath);
	}
	
	return FConfigCacheIni::NormalizeConfigIniPath(FinalPath);
}

void UConfigUtility::FlushConfig(const FString& ConfigFile)
{
	if (GConfig)
	{
		GConfig->Flush(false, *NormalizeConfigPath(ConfigFile));
	}
	else
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[ConfigUtility][FlushConfig]: GConfig is null, cannot flush")));
	}
}

void UConfigUtility::SetFlushOnWrite(bool bFlush)
{
	bAutoFlush = bFlush;
}

// ========================================================================
// 1. Get (Custom Path) 实现
// ========================================================================

FString UConfigUtility::GetConfigString(const FString& ConfigPath, const FString& Section, const FString& Key, FString Default)
{
	if (!GConfig) return Default;
    
	FString Result;
	FString SafePath = NormalizeConfigPath(ConfigPath);
    
	if (FPaths::FileExists(SafePath))
	{
		if (GConfig->GetString(*Section, *Key, Result, *SafePath))
		{
			return Result;
		}
	}
	else
	{
		// 与其他 Get* 行为保持一致：文件不存在时记录告警，返回默认值
		JustLog(ELogSeverity::Warning, FString::Printf(TEXT("[ConfigUtility][GetConfigString]: File not found, using Default. Path: %s"), *SafePath));
	}
	return Default;
}

int32 UConfigUtility::GetConfigInt(const FString& ConfigPath, const FString& Section, const FString& Key, int32 Default)
{
	int32 Val;
	return Internal_TryGet(ConfigPath, Section, Key, Val, &FConfigCacheIni::GetInt) ? Val : Default;
}

float UConfigUtility::GetConfigFloat(const FString& ConfigPath, const FString& Section, const FString& Key, float Default)
{
	float Val;
	return Internal_TryGet(ConfigPath, Section, Key, Val, &FConfigCacheIni::GetFloat) ? Val : Default;
}

bool UConfigUtility::GetConfigBool(const FString& ConfigPath, const FString& Section, const FString& Key, bool Default)
{
	bool Val;
	return Internal_TryGet(ConfigPath, Section, Key, Val, &FConfigCacheIni::GetBool) ? Val : Default;
}

FVector UConfigUtility::GetConfigVector(const FString& ConfigPath, const FString& Section, const FString& Key, FVector Default)
{
	FVector Val;
	return Internal_TryGet(ConfigPath, Section, Key, Val, &FConfigCacheIni::GetVector) ? Val : Default;
}

FRotator UConfigUtility::GetConfigRotator(const FString& ConfigPath, const FString& Section, const FString& Key, FRotator Default)
{
	FRotator Val;
	return Internal_TryGet(ConfigPath, Section, Key, Val, &FConfigCacheIni::GetRotator) ? Val : Default;
}

FColor UConfigUtility::GetConfigColor(const FString& ConfigPath, const FString& Section, const FString& Key, FColor Default)
{
	FColor Val;
	return Internal_TryGet(ConfigPath, Section, Key, Val, &FConfigCacheIni::GetColor) ? Val : Default;
}

TArray<FString> UConfigUtility::GetConfigArray(const FString& ConfigPath, const FString& Section, const FString& Key)
{
	TArray<FString> Val;
	if (!GConfig)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[ConfigUtility][GetConfigArray]: GConfig is null")));
		return Val;
	}

	if (ConfigPath.IsEmpty() || Section.IsEmpty() || Key.IsEmpty())
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[ConfigUtility][GetConfigArray]: Invalid Parameters. Path:[%s], Section:[%s], Key:[%s]"), *ConfigPath, *Section, *Key));
		return Val;
	}

	FString SafePath = NormalizeConfigPath(ConfigPath);
	if (!FPaths::FileExists(SafePath))
	{
		JustLog(ELogSeverity::Warning, FString::Printf(TEXT("[ConfigUtility][GetConfigArray]: Config file not found: %s"), *SafePath));
		return Val;
	}
	
	if (GConfig->GetArray(*Section, *Key, Val, *SafePath) > 0)
	{
		return Val;
	}
	return Val; // Empty
}

TArray<FString> UConfigUtility::GetConfigSingleLineArray(const FString& ConfigPath, const FString& Section, const FString& Key)
{
	TArray<FString> Val;
	if (!GConfig)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[ConfigUtility][GetConfigSingleLineArray]: GConfig is null")));
		return Val;
	}

	if (ConfigPath.IsEmpty() || Section.IsEmpty() || Key.IsEmpty())
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[ConfigUtility][GetConfigSingleLineArray]: Invalid Parameters. Path:[%s], Section:[%s], Key:[%s]"), *ConfigPath, *Section, *Key));
		return Val;
	}

	FString SafePath = NormalizeConfigPath(ConfigPath);
	if (!FPaths::FileExists(SafePath))
	{
		JustLog(ELogSeverity::Warning, FString::Printf(TEXT("[ConfigUtility][GetConfigSingleLineArray]: Config file not found: %s"), *SafePath));
		return Val;
	}

	GConfig->GetSingleLineArray(*Section, *Key, Val, *SafePath);
	return Val;
}
// ========================================================================
// 2. Get (Default Path) 实现
// ========================================================================

FString UConfigUtility::GetDefaultConfigString(const FString& Section, const FString& Key, FString Default)
{
	return GetConfigString(DefaultConfigFileName, Section, Key, Default);
}

int32 UConfigUtility::GetDefaultConfigInt(const FString& Section, const FString& Key, int32 Default)
{
	return GetConfigInt(DefaultConfigFileName, Section, Key, Default);
}

float UConfigUtility::GetDefaultConfigFloat(const FString& Section, const FString& Key, float Default)
{
	return GetConfigFloat(DefaultConfigFileName, Section, Key, Default);
}

bool UConfigUtility::GetDefaultConfigBool(const FString& Section, const FString& Key, bool Default)
{
	return GetConfigBool(DefaultConfigFileName, Section, Key, Default);
}

FVector UConfigUtility::GetDefaultConfigVector(const FString& Section, const FString& Key, FVector Default)
{
	return GetConfigVector(DefaultConfigFileName, Section, Key, Default);
}

FRotator UConfigUtility::GetDefaultConfigRotator(const FString& Section, const FString& Key, FRotator Default)
{
	return GetConfigRotator(DefaultConfigFileName, Section, Key, Default);
}

FColor UConfigUtility::GetDefaultConfigColor(const FString& Section, const FString& Key, FColor Default)
{
	return GetConfigColor(DefaultConfigFileName, Section, Key, Default);
}

TArray<FString> UConfigUtility::GetDefaultConfigArray(const FString& Section, const FString& Key)
{
	return GetConfigArray(DefaultConfigFileName, Section, Key);
}

TArray<FString> UConfigUtility::GetDefaultConfigSingleLineArray(const FString& Section, const FString& Key)
{
	return GetConfigSingleLineArray(DefaultConfigFileName, Section, Key);
}
// ========================================================================
// 3. Try Get (Custom Path) 实现
// ========================================================================

void UConfigUtility::TryGetConfigString(const FString& ConfigPath, const FString& Section, const FString& Key, FString& OutValue, EConfigOutcome& Outcome)
{
	// String 需强制转换函数指针或单独写逻辑，这里单独写以防编译器歧义
	if (!GConfig)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[ConfigUtility][TryGetConfigString]: GConfig is null")));
		Outcome = EConfigOutcome::NotFound;
		return;
	}

	if (ConfigPath.IsEmpty() || Section.IsEmpty() || Key.IsEmpty())
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[ConfigUtility][TryGetConfigString]: Invalid Parameters. Path:[%s], Section:[%s], Key:[%s]"), *ConfigPath, *Section, *Key));
		Outcome = EConfigOutcome::NotFound;
		return;
	}

	FString SafePath = NormalizeConfigPath(ConfigPath);
	if (!FPaths::FileExists(SafePath))
	{
		// 文件不存在时，不打印 Warning，只返回 NotFound
		Outcome = EConfigOutcome::NotFound;
		return;
	}

	bool bFound = GConfig->GetString(*Section, *Key, OutValue, *SafePath);
	Outcome = bFound ? EConfigOutcome::Found : EConfigOutcome::NotFound;
}

void UConfigUtility::TryGetConfigInt(const FString& ConfigPath, const FString& Section, const FString& Key, int32& OutValue, EConfigOutcome& Outcome)
{
	Internal_TryGet_Enum(ConfigPath, Section, Key, OutValue, Outcome, &FConfigCacheIni::GetInt);
}

void UConfigUtility::TryGetConfigFloat(const FString& ConfigPath, const FString& Section, const FString& Key, float& OutValue, EConfigOutcome& Outcome)
{
	Internal_TryGet_Enum(ConfigPath, Section, Key, OutValue, Outcome, &FConfigCacheIni::GetFloat);
}

void UConfigUtility::TryGetConfigBool(const FString& ConfigPath, const FString& Section, const FString& Key, bool& OutValue, EConfigOutcome& Outcome)
{
	Internal_TryGet_Enum(ConfigPath, Section, Key, OutValue, Outcome, &FConfigCacheIni::GetBool);
}

void UConfigUtility::TryGetConfigVector(const FString& ConfigPath, const FString& Section, const FString& Key, FVector& OutValue, EConfigOutcome& Outcome)
{
	Internal_TryGet_Enum(ConfigPath, Section, Key, OutValue, Outcome, &FConfigCacheIni::GetVector);
}

void UConfigUtility::TryGetConfigRotator(const FString& ConfigPath, const FString& Section, const FString& Key, FRotator& OutValue, EConfigOutcome& Outcome)
{
	Internal_TryGet_Enum(ConfigPath, Section, Key, OutValue, Outcome, &FConfigCacheIni::GetRotator);
}

void UConfigUtility::TryGetConfigColor(const FString& ConfigPath, const FString& Section, const FString& Key, FColor& OutValue, EConfigOutcome& Outcome)
{
	Internal_TryGet_Enum(ConfigPath, Section, Key, OutValue, Outcome, &FConfigCacheIni::GetColor);
}

void UConfigUtility::TryGetConfigArray(const FString& ConfigPath, const FString& Section, const FString& Key, TArray<FString>& OutValue, EConfigOutcome& Outcome)
{
	if (!GConfig)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[ConfigUtility][TryGetConfigArray]: GConfig is null")));
		Outcome = EConfigOutcome::NotFound;
		return;
	}

	if (ConfigPath.IsEmpty() || Section.IsEmpty() || Key.IsEmpty())
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[ConfigUtility][TryGetConfigArray]: Invalid Parameters. Path:[%s], Section:[%s], Key:[%s]"), *ConfigPath, *Section, *Key));
		Outcome = EConfigOutcome::NotFound;
		return;
	}

	FString SafePath = NormalizeConfigPath(ConfigPath);
	if (!FPaths::FileExists(SafePath))
	{
		// 文件不存在时，不打印 Warning，只返回 NotFound
		Outcome = EConfigOutcome::NotFound;
		return;
	}

	bool bFound = (GConfig->GetArray(*Section, *Key, OutValue, *SafePath) > 0);
	Outcome = bFound ? EConfigOutcome::Found : EConfigOutcome::NotFound;
}
void UConfigUtility::TryGetConfigSingleLineArray(const FString& ConfigPath, const FString& Section, const FString& Key, TArray<FString>& OutValue, EConfigOutcome& Outcome)
{
	if (!GConfig)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[ConfigUtility][TryGetConfigSingleLineArray]: GConfig is null")));
		Outcome = EConfigOutcome::NotFound;
		return;
	}

	if (ConfigPath.IsEmpty() || Section.IsEmpty() || Key.IsEmpty())
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[ConfigUtility][TryGetConfigSingleLineArray]: Invalid Parameters. Path:[%s], Section:[%s], Key:[%s]"), *ConfigPath, *Section, *Key));
		Outcome = EConfigOutcome::NotFound;
		return;
	}

	FString SafePath = NormalizeConfigPath(ConfigPath);
	if (!FPaths::FileExists(SafePath))
	{
		// 文件不存在时，不打印 Warning，只返回 NotFound
		Outcome = EConfigOutcome::NotFound;
		return;
	}

	bool bFound = (GConfig->GetSingleLineArray(*Section, *Key, OutValue, *SafePath)>0);
	Outcome = bFound ? EConfigOutcome::Found : EConfigOutcome::NotFound;
}
// ========================================================================
// 4. Try Get (Default Path) 实现
// ========================================================================

void UConfigUtility::TryGetDefaultConfigString(const FString& Section, const FString& Key, FString& OutValue, EConfigOutcome& Outcome)
{
	TryGetConfigString(DefaultConfigFileName, Section, Key, OutValue, Outcome);
}

void UConfigUtility::TryGetDefaultConfigInt(const FString& Section, const FString& Key, int32& OutValue, EConfigOutcome& Outcome)
{
	TryGetConfigInt(DefaultConfigFileName, Section, Key, OutValue, Outcome);
}

void UConfigUtility::TryGetDefaultConfigFloat(const FString& Section, const FString& Key, float& OutValue, EConfigOutcome& Outcome)
{
	TryGetConfigFloat(DefaultConfigFileName, Section, Key, OutValue, Outcome);
}

void UConfigUtility::TryGetDefaultConfigBool(const FString& Section, const FString& Key, bool& OutValue, EConfigOutcome& Outcome)
{
	TryGetConfigBool(DefaultConfigFileName, Section, Key, OutValue, Outcome);
}

void UConfigUtility::TryGetDefaultConfigVector(const FString& Section, const FString& Key, FVector& OutValue, EConfigOutcome& Outcome)
{
	TryGetConfigVector(DefaultConfigFileName, Section, Key, OutValue, Outcome);
}

void UConfigUtility::TryGetDefaultConfigRotator(const FString& Section, const FString& Key, FRotator& OutValue, EConfigOutcome& Outcome)
{
	TryGetConfigRotator(DefaultConfigFileName, Section, Key, OutValue, Outcome);
}

void UConfigUtility::TryGetDefaultConfigColor(const FString& Section, const FString& Key, FColor& OutValue, EConfigOutcome& Outcome)
{
	TryGetConfigColor(DefaultConfigFileName, Section, Key, OutValue, Outcome);
}

void UConfigUtility::TryGetDefaultConfigArray(const FString& Section, const FString& Key, TArray<FString>& OutValue, EConfigOutcome& Outcome)
{
	TryGetConfigArray(DefaultConfigFileName, Section, Key, OutValue, Outcome);
}

void UConfigUtility::TryGetDefaultConfigSingleLineArray(const FString& Section, const FString& Key, TArray<FString>& OutValue, EConfigOutcome& Outcome)
{
	TryGetConfigSingleLineArray(DefaultConfigFileName, Section, Key, OutValue, Outcome);
}
// ========================================================================
// Setters 实现
// ========================================================================

void UConfigUtility::SetConfigString(const FString& ConfigPath, const FString& Section, const FString& Key, const FString& Value)
{
	if (!GConfig)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[ConfigUtility][SetConfigString]: GConfig is null, write aborted")));
		return;
	}
	if (ConfigPath.IsEmpty() || Section.IsEmpty() || Key.IsEmpty())
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[ConfigUtility][SetConfigString]: Invalid Parameters. Path:[%s], Section:[%s], Key:[%s]"), *ConfigPath, *Section, *Key));
		return;
	}

	FString SafePath = NormalizeConfigPath(ConfigPath);
	if (!PrepareConfigFileForWrite(SafePath))
	{
		return;
	}

	GConfig->SetString(*Section, *Key, *Value, *SafePath);
	if (bAutoFlush)
	{
		GConfig->Flush(false, *SafePath);
	}
}

void UConfigUtility::SetConfigInt(const FString& ConfigPath, const FString& Section, const FString& Key, int32 Value)
{
	Internal_Set(ConfigPath, Section, Key, Value, &FConfigCacheIni::SetInt);
}

void UConfigUtility::SetConfigFloat(const FString& ConfigPath, const FString& Section, const FString& Key, float Value)
{
	Internal_Set(ConfigPath, Section, Key, Value, &FConfigCacheIni::SetFloat);
}

void UConfigUtility::SetConfigBool(const FString& ConfigPath, const FString& Section, const FString& Key, bool Value)
{
	Internal_Set(ConfigPath, Section, Key, Value, &FConfigCacheIni::SetBool);
}

void UConfigUtility::SetConfigVector(const FString& ConfigPath, const FString& Section, const FString& Key, const FVector& Value)
{
	Internal_Set(ConfigPath, Section, Key, Value, &FConfigCacheIni::SetVector);
}

void UConfigUtility::SetConfigRotator(const FString& ConfigPath, const FString& Section, const FString& Key, const FRotator& Value)
{
	Internal_Set(ConfigPath, Section, Key, Value, &FConfigCacheIni::SetRotator);
}

void UConfigUtility::SetConfigColor(const FString& ConfigPath, const FString& Section, const FString& Key, const FColor& Value)
{
	Internal_Set(ConfigPath, Section, Key, Value, &FConfigCacheIni::SetColor);
}

void UConfigUtility::SetConfigArray(const FString& ConfigPath, const FString& Section, const FString& Key, const TArray<FString>& Value)
{
	if (!GConfig)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[ConfigUtility][SetConfigArray]: GConfig is null, write aborted")));
		return;
	}
	if (ConfigPath.IsEmpty() || Section.IsEmpty() || Key.IsEmpty())
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[ConfigUtility][SetConfigArray]: Invalid Parameters. Path:[%s], Section:[%s], Key:[%s]"), *ConfigPath, *Section, *Key));
		return;
	}

	FString SafePath = NormalizeConfigPath(ConfigPath);
	if (!PrepareConfigFileForWrite(SafePath))
	{
		return;
	}

	GConfig->SetArray(*Section, *Key, Value, *SafePath);
	if (bAutoFlush)
	{
		GConfig->Flush(false, *SafePath);
	}
}
void UConfigUtility::SetConfigSingleLineArray(const FString& ConfigPath, const FString& Section, const FString& Key, const TArray<FString>& Value)
{
	Internal_Set(ConfigPath, Section, Key, Value, &FConfigCacheIni::SetSingleLineArray);
}

// ========================================================================
// Setters (Default Path) 实现
// ========================================================================

void UConfigUtility::SetDefaultConfigString(const FString& Section, const FString& Key, const FString& Value)
{
	SetConfigString(DefaultConfigFileName, Section, Key, Value);
}

void UConfigUtility::SetDefaultConfigInt(const FString& Section, const FString& Key, int32 Value)
{
	SetConfigInt(DefaultConfigFileName, Section, Key, Value);
}

void UConfigUtility::SetDefaultConfigFloat(const FString& Section, const FString& Key, float Value)
{
	SetConfigFloat(DefaultConfigFileName, Section, Key, Value);
}

void UConfigUtility::SetDefaultConfigBool(const FString& Section, const FString& Key, bool Value)
{
	SetConfigBool(DefaultConfigFileName, Section, Key, Value);
}

void UConfigUtility::SetDefaultConfigVector(const FString& Section, const FString& Key, const FVector& Value)
{
	SetConfigVector(DefaultConfigFileName, Section, Key, Value);
}

void UConfigUtility::SetDefaultConfigRotator(const FString& Section, const FString& Key, const FRotator& Value)
{
	SetConfigRotator(DefaultConfigFileName, Section, Key, Value);
}

void UConfigUtility::SetDefaultConfigColor(const FString& Section, const FString& Key, const FColor& Value)
{
	SetConfigColor(DefaultConfigFileName, Section, Key, Value);
}

void UConfigUtility::SetDefaultConfigArray(const FString& Section, const FString& Key, const TArray<FString>& Value)
{
	SetConfigArray(DefaultConfigFileName, Section, Key, Value);
}

void UConfigUtility::SetDefaultConfigSingleLineArray(const FString& Section, const FString& Key, const TArray<FString>& Value)
{
	SetConfigSingleLineArray(DefaultConfigFileName, Section, Key, Value);
}
