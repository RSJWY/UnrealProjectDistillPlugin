# ConfigUtility（ProjectDistillPlugins）

`UConfigUtility` 是针对 Unreal Engine 的 `.ini` 配置读写工具库，封装 `GConfig` 的常用能力，
提供蓝图与 C++ 统一的接口，并支持路径标准化、批量写入控制与数组格式扩展。
`UFileUtility` 负责配置目录定位与自定义配置文件创建。

- 头文件：`Source/ProjectDistillPlugins/Public/Utility/ConfigUtility.h`
- 实现：`Source/ProjectDistillPlugins/Private/Utility/ConfigUtility.cpp`
- 路径/建文件：`Source/ProjectDistillPlugins/Public/Utility/FileUtility.h`
- 启动初始化：`Source/ProjectDistillPlugins/Private/ProjectDistillPlugins.cpp`

## 默认文件与目录

- 默认配置文件名：`ProjectConfig.ini`
- 配置目录（编辑器与运行时相同）：`<Project>/Config/ProjectConfig/`
- 模块启动（`PostEngineInit`）时会自动确保该目录和 `ProjectConfig.ini` 存在。
- 相对路径视为相对 `UFileUtility::GetConfigPath()` 的子路径，例如 `Settings.ini`、`Video/Settings.ini`；
  绝对路径原样使用；没有扩展名时自动补 `.ini`。

## 蓝图节点

所有函数都是 `UBlueprintFunctionLibrary` 的 `BlueprintPure` / `BlueprintCallable`，分类为：

- `ConfigUtility|Get (Default Path)` / `ConfigUtility|Get (Custom Path)`：带默认值读取，纯函数
- `ConfigUtility|Check (Default Path)` / `ConfigUtility|Check (Custom Path)`：`TryGet*`，带 Found / NotFound 执行引脚
- `ConfigUtility|Set (Default Path)` / `ConfigUtility|Set (Custom Path)`：写入
- `ConfigUtility|System`：`GetDefaultConfigFileName`、`NormalizeConfigPath`、`FlushConfig`、`SetFlushOnWrite`

## C++ 快速上手

```cpp
#include "Utility/ConfigUtility.h"

float MaxHealth = UConfigUtility::GetDefaultConfigFloat(TEXT("Player"), TEXT("MaxHealth"), 100.0f);

FString ServerIP = UConfigUtility::GetConfigString(
    TEXT("Network.ini"), TEXT("Network"), TEXT("IP"), TEXT("127.0.0.1"));

FVector SpawnPoint;
EConfigOutcome Outcome;
UConfigUtility::TryGetDefaultConfigVector(TEXT("Level"), TEXT("SpawnPoint"), SpawnPoint, Outcome);
if (Outcome == EConfigOutcome::Found) { SetActorLocation(SpawnPoint); }

TArray<FString> QualityList = { TEXT("Low"), TEXT("Medium"), TEXT("High") };
UConfigUtility::SetConfigArray(TEXT("Video/Quality.ini"), TEXT("Video"), TEXT("QualityLevels"), QualityList);
UConfigUtility::SetConfigSingleLineArray(TEXT("Video/Presets.ini"), TEXT("Video"), TEXT("Presets"), QualityList);
```

## API 一览

系统函数：

| 函数 | 说明 |
| --- | --- |
| `GetDefaultConfigFileName()` | 返回默认文件名 `ProjectConfig.ini` |
| `NormalizeConfigPath(ConfigFile)` | 补全配置目录、补 `.ini` 后缀并标准化路径；空字符串返回空 |
| `FlushConfig(ConfigFile)` | 把指定配置文件的内存缓存写入磁盘 |
| `SetFlushOnWrite(bool)` | 设置 `Set*` 后是否立即落盘（默认 `true`） |

读取（`GetConfig*` / `GetDefaultConfig*`，带 `Default` 参数，找不到返回默认值）：

`String`、`Int`、`Float`、`Bool`、`Vector`、`Rotator`、`Color`、`Array`、`SingleLineArray`

检查（`TryGetConfig*` / `TryGetDefaultConfig*`，输出 `OutValue` 和 `EConfigOutcome`）：

同样覆盖以上全部类型。

写入（`SetConfig*` / `SetDefaultConfig*`）：

同样覆盖以上全部类型。

## 路径与写入行为细节

- `NormalizeConfigPath("ProjectConfig.ini")` → `<配置目录>/ProjectConfig.ini`
- `NormalizeConfigPath("Video/Settings.ini")` → `<配置目录>/Video/Settings.ini`
- `NormalizeConfigPath("D:/Configs/Game.ini")` → `D:/Configs/Game.ini`（绝对路径原样使用）
- 相对路径不要重复写基础目录名（例如不要传 `ProjectConfig/ProjectConfig.ini`）。
- 读取前会检查文件是否存在：文件不存在时 `Get*` 返回 `Default`、`TryGet*` 返回 `NotFound`。
- 写入通过 `GConfig->Set*` 完成，并直接调用 `GConfig->Flush(false, Path)` 保存到磁盘。
- `Set*` 在写入前会自动创建缺失的父目录和空配置文件，并确保该文件在 `GConfig` 中处于“可保存”状态
  （UE 5.9 中 `GConfig` 懒加载的外部 ini 是 `NoSave` 的，`Flush` 不会落盘；本插件用 `GConfig->LoadFile`
  建立可保存的配置分支）。因此可以直接写入新的自定义文件，写入后重启仍能读到；
  `UFileUtility::CreateCustomConfigFile()` 可用于单独预先创建目录和空文件。
- 引擎保存 ini 时会在文件头写入 `;METADATA=(Diff=true, UseCommands=true)` 并重排内容，这是 UE 5.9 的正常行为。
- `bAutoFlush` 是进程级全局开关；批量写入时：
  `SetFlushOnWrite(false)` → 多次 `Set*` → `FlushConfig(file)` → `SetFlushOnWrite(true)`。
- 依赖 `GConfig`，请在游戏线程调用。
- 数组格式：标准数组为多行 `Key=A` / `Key=B`；单行数组为 `Key=(A,B,...)`。

## 打包说明

`Config/ProjectConfig/**` 通过 `ProjectDistillPlugins.Build.cs` 的 `RuntimeDependencies` 以散文件形式发布；
同时 `Config/DefaultGame.ini` 的 `[Staging]` 中列出：

```ini
[Staging]
+DisallowedConfigFiles=ProjectDistill/Config/ProjectConfig/ProjectConfig.ini
```

新增运行时配置文件时，请同步添加对应的 `+DisallowedConfigFiles` 行，避免被 UAT 先一步按引擎配置打进 pak。
