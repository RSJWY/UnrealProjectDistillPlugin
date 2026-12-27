# ProjectDistillPlugins

ProjectDistill 的运行时通用插件。当前包含从
`E:\Unreal\PluginsDevProject\Plugins\ProjectPlugins` 的**配置工具**迁移而来的：

- `UConfigUtility`：基于 `GConfig` 的 `.ini` 读写工具库（C++ / 蓝图通用）
- `UFileUtility`：配置目录定位、自定义配置文件创建

只迁移了配置相关代码。原插件里的 BOS、ComfyUI、Quality、License、Window、ZXing 等没有带过来，
也不再依赖 ALS（AdvancedLoggingSystem）；本插件只依赖 `Core`、`CoreUObject`、`Engine`。

## 目录结构

```
Plugins/ProjectDistillPlugins/
├─ ProjectDistillPlugins.uplugin
├─ README.md
├─ ConfigUtility.md                      # API 说明
└─ Source/ProjectDistillPlugins/
   ├─ ProjectDistillPlugins.Build.cs
   ├─ Public/
   │  ├─ ProjectDistillPlugins.h         # 模块入口 + LogProjectDistillPlugins 日志类别
   │  └─ Utility/
   │     ├─ ConfigUtility.h               # UConfigUtility / EConfigOutcome
   │     └─ FileUtility.h                 # UFileUtility
   └─ Private/
      ├─ ProjectDistillPlugins.cpp        # 启动时确保配置目录和默认配置文件存在
      └─ Utility/
         ├─ ConfigUtility.cpp
         └─ FileUtility.cpp
```

相关文件（插件外）：

- `Config/ProjectConfig/ProjectConfig.ini`：项目运行时配置的默认文件（模板），随项目一起维护。
- `ProjectDistill.uproject`：已启用 `ProjectDistillPlugins`。
- `Config/DefaultGame.ini`：`[Staging]` 中已把 `ProjectConfig.ini` 加入 `+DisallowedConfigFiles`。

## 运行时行为

- 模块类型 `Runtime`，加载阶段 `PostEngineInit`；`StartupModule()` 会调用 `EnsureConfigFile()`
  确保配置目录和默认的 `ProjectConfig.ini` 存在（缺失时自动创建）。
- 配置目录（编辑器与运行时相同）：

  ```
  <项目>/Config/ProjectConfig/
  ```

- 默认配置文件：`ProjectConfig.ini`。
- 自定义路径若为相对路径，视为相对配置目录的路径，例如 `Network.ini`、`Video/Settings.ini`；
  绝对路径原样使用；未写扩展名会自动补 `.ini`。

## 快速上手（C++）

调用方模块需要先在自己的 `*.Build.cs` 里声明依赖（本项目即
`Source/ProjectDistill/ProjectDistill.Build.cs`）：

```csharp
PublicDependencyModuleNames.Add("ProjectDistillPlugins");
```

蓝图节点则不需要这一步，启用插件后直接在蓝图里搜索 `Get/Set/TryGet Config*` 节点即可。

```cpp
#include "Utility/ConfigUtility.h"

// 读写默认文件 ProjectConfig.ini
FString PlayerName = UConfigUtility::GetDefaultConfigString(TEXT("Player"), TEXT("Name"), TEXT("Guest"));
UConfigUtility::SetDefaultConfigString(TEXT("Player"), TEXT("Name"), TEXT("Alice"));

// 读写自定义文件 <Project>/Config/ProjectConfig/Network.ini
FString ServerIP = UConfigUtility::GetConfigString(TEXT("Network.ini"), TEXT("Network"), TEXT("IP"), TEXT("127.0.0.1"));
UConfigUtility::SetConfigString(TEXT("Network.ini"), TEXT("Network"), TEXT("IP"), TEXT("10.0.0.1"));

// 区分“键不存在”和“键存在”
FVector SpawnPoint;
EConfigOutcome Outcome;
UConfigUtility::TryGetDefaultConfigVector(TEXT("Level"), TEXT("SpawnPoint"), SpawnPoint, Outcome);
if (Outcome == EConfigOutcome::Found) { /* ... */ }

// 批量写入：关闭自动落盘 -> 多次写入 -> 手动刷新 -> 恢复自动落盘
UConfigUtility::SetFlushOnWrite(false);
UConfigUtility::SetConfigInt(TEXT("Stats.ini"), TEXT("Stats"), TEXT("Counter"), 1);
UConfigUtility::SetConfigInt(TEXT("Stats.ini"), TEXT("Stats"), TEXT("Counter"), 2);
UConfigUtility::FlushConfig(TEXT("Stats.ini"));
UConfigUtility::SetFlushOnWrite(true);
```

## 使用注意

1. **新文件会自动创建并真正落盘**：`Set*` 写入前会自动补齐缺失的父目录、创建空文件，并通过
   `GConfig->LoadFile` 以可保存的方式载入该文件，再写入并 `Flush`。迁移时修复了 UE 5.9 下的一个坑：
   `GConfig` 懒加载的外部 ini 会被标记为 `NoSave`，原版直接 `Set*` + `Flush` 只改内存、不落盘，
   重启后丢失。`UFileUtility::CreateCustomConfigFile(TEXT("Video/Settings.ini"))` 仍可用于单独预先创建目录和空文件。
2. **写入是自动落盘的**：`bAutoFlush` 默认为 `true`，每次 `Set*` 都会 `Flush`；
   批量写入时用 `SetFlushOnWrite(false)` + `FlushConfig()` 减少磁盘 IO。该开关是进程级全局状态。
3. **只在游戏线程调用**：底层依赖 `GConfig` 的内存缓存，不是线程安全的。
4. **读取会先检查文件存在**：文件不存在时 `Get*` 返回默认值、`TryGet*` 返回 `NotFound`。
   文件存在但 Key 不存在时，`Get*` 返回传入的 `Default`。
5. **打包**：`ProjectDistillPlugins.Build.cs` 通过 `RuntimeDependencies` 把 `Config/ProjectConfig/**`
   作为散文件（NonUFS）发布；`DefaultGame.ini` 的 `+DisallowedConfigFiles` 阻止 UAT 把它当普通
   引擎配置打进 pak。以后在 `Config/ProjectConfig` 下新增 `.ini` 时，记得同步往
   `+DisallowedConfigFiles` 里加一行，否则新文件可能被打进 pak 而无法在包外修改。

## 与旧插件（ProjectPlugins）的差异

| 项目 | 旧 ProjectPlugins | 新 ProjectDistillPlugins |
| --- | --- | --- |
| 模块名 / API 宏 | `ProjectPlugins` / `PROJECTPLUGINS_API` | `ProjectDistillPlugins` / `PROJECTDISTILLPLUGINS_API` |
| 日志 | ALS `JustLog`、`ProjectPluginsLog` | `UE_LOG(LogProjectDistillPlugins, ...)`，无 ALS 依赖 |
| 蓝图类路径 | `/Script/ProjectPlugins.ConfigUtility` | `/Script/ProjectDistillPlugins.ConfigUtility` |
| 函数 / 节点名称 | — | 保持不变（以头文件和 `ConfigUtility.md` 为准） |
| 配置目录 | `<项目>/Config/ProjectConfig/` | 相同 |
| 写入落盘 | 文件不存在时静默写失败；UE 5.9 下懒加载的外部 ini 不可保存 | `Set*` 自动建文件，`LoadFile` 建立可保存分支，实测可跨进程读回 |

注意：旧 ProjectPlugins 里的 README 中 `NormalizeConfigIniPath`、`ConfigFileFlush`、`ReadIniByPathString`
等名称是过时文档；本插件沿用当前代码里真实存在的 `NormalizeConfigPath`、`FlushConfig`、
`SetFlushOnWrite`、`GetConfigString` 等命名。

不要在本项目里同时启用旧的 `ProjectPlugins`：两个模块会有同名的 `UConfigUtility` / `UFileUtility` 类。
