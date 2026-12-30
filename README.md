# UnrealProjectDistillPlugin

[![License: MITNC-1.0](https://img.shields.io/badge/License-MITNC--1.0-red.svg)](https://github.com/the-shop/mitnc/blob/main/versions/MITNC-1.0/LICENSE)

面向 Unreal Engine **5.9（Win64）** 的 C++ 运行时通用工具插件。提供 `.ini` 配置读写、文件操作、Windows 窗口控制、硬件标识读取、图片转纹理、HTTP(S) URL 校验、二维码生成，以及游戏线程任务调度工具。

- 插件仓库：<https://github.com/RSJWY/UnrealProjectDistillPlugin>
- 开发与验证宿主工程：[ProjectDistill](https://github.com/RSJWY/ProjectDistill)（本仓库作为其子模块挂载在 `Plugins/UnrealProjectDistillPlugin/`）
- 日志依赖：[AdvancedLoggingSystem（ALS）](https://fab.com/s/64efe02d3f99)，插件内日志统一通过 ALS 输出

> **说明**：本插件只提供通用运行时工具，**不包含任何授权/许可证校验逻辑**（无验签、到期判断、授权文件或联网校时）。硬件相关接口仅用于读取本机信息或生成设备特征码。

---

## 功能概览

| 功能 | 入口类 / 函数 | 所在模块 | 蓝图分类 |
| --- | --- | --- | --- |
| `.ini` 配置读写 | `UConfigUtility` | `ProjectDistillPlugins` | `ConfigUtility\|...` |
| 配置路径与文件创建 | `UFileUtility` | `ProjectDistillPlugins` | `FileUtility` |
| 通用 / 硬件标识 / 图片转纹理 | `UCommonUtility` | `ProjectDistillPlugins` | `CommonUtility` |
| Windows 窗口操作 | `UWindowUtility` | `ProjectDistillPlugins` | `WindowUtility` |
| HTTP(S) URL 校验 | `UNetworkUtility` | `ProjectDistillPlugins` | `Network Utilities` |
| 二维码生成 | `UZXingUtility::GenerateQRCode` | `ProjectDistillZXing` | `ZXing\|Generation` |
| 游戏线程任务调度 | `FGameThreadExecutorUtility` | `ProjectDistillPlugins` | 仅 C++ |

除 `FGameThreadExecutorUtility`（纯 C++ 类）外，其余工具类均为 `UBlueprintFunctionLibrary`，可直接在蓝图中搜索节点使用。

### 各工具能力简介

- **配置读写（`UConfigUtility` / `UFileUtility`）**
  - 支持 `String`、`Int`、`Float`、`Bool`、`Vector`、`Rotator`、`Color` 及多行/单行字符串数组的读写。
  - 三组读取接口：`Get*`（文件或键缺失时返回传入的默认值）、`TryGet*`（通过 `EConfigOutcome::Found` / `NotFound` 区分键是否存在）、以及 `GetDefault*` 系列（固定使用默认配置文件 `ProjectConfig.ini`，只需传 `Section`、`Key`）。
  - 写入前自动创建缺失的父目录和空 `.ini` 文件，并通过 `GConfig->LoadFile` 确保外部 ini 可落盘保存；默认每次写入自动 `Flush`，可用 `SetFlushOnWrite(false)` + `FlushConfig()` 做批量写入。
  - 自定义路径支持相对路径（相对 `<项目>/Config/ProjectConfig/` 解析）和绝对路径，省略扩展名时自动补 `.ini`。
  - `UFileUtility` 提供 `GetConfigPath()`（获取配置目录）和 `CreateCustomConfigFile(ConfigFile)`（预先创建目录和空配置文件）。
- **通用与硬件标识（`UCommonUtility`）**
  - 基础工具：`IsEditorMode()`、`ReadText()`（读取 `<项目>/Config/` 下的相对路径文本）。
  - 字节/编码：`BytesToStringUtf8`、`StringToBytesUtf8`、`BytesToHex`、`HexToBytes`、`HexToInt`。
  - 硬件标识：`GetSystemMachineGuid()`（注册表 `MachineGuid`，失败回退 `FPlatformMisc::GetDeviceId()`）、`GetMachineCode()`（SHA-256 特征码）、`GetMacAddressInfo()`、`GetBOISInfo()`、`GetBaseBoardInfo()`（后两者通过 WMI COM 直接查询，不调用已被新版 Windows 移除的 `wmic.exe`）。
  - 图片转纹理：`CreateTextureFromBytes`（返回 `UTexture2DDynamic*`）、`ConvertBytesToTexture2D`（返回 `UTexture2D*`），由 `ImageWrapper` 自动识别常见图片格式并解码为 BGRA8。
- **窗口操作（`UWindowUtility`）**
  - `SetWindowOnTop`（置顶切换）、`PopUpWindow`（系统消息框）、`SetWindowPosition`（按窗口标题移动/缩放并置顶，使用 `FindWindowW` 支持中文标题）、`ResizeWindow`（调整 UE 游戏窗口）、`SimMouseClickEvent`（模拟完整鼠标左键单击）、`BringUEWindowToFront`（还原并激活 UE 窗口）。
  - 除 `PopUpWindow` 外，其余窗口操作仅在非编辑器 Game 模式下执行；在编辑器模式下会跳过并记录一条 `Warning` 日志。
- **网络校验（`UNetworkUtility`）**
  - `IsValidWebURL`：仅允许 `http://` / `https://`（不区分大小写），要求有效主机名，支持域名、`localhost`、IPv4、方括号 IPv6，端口范围 `1-65535`，支持路径、查询串和片段；拒绝空白控制字符及未编码的特殊字符。
- **二维码生成（`UZXingUtility`）**
  - 基于 ZXing-C++ v2.3.0，按指定宽高（像素）和静区像素宽度生成 `UTexture2D`（`TF_Nearest`、sRGB，Transient 生命周期由调用方持有）。
- **游戏线程调度（`FGameThreadExecutorUtility`）**
  - `ExecuteOnGameThread`：游戏线程调用时立即同步执行；工作线程调用时投递到游戏线程异步执行（立即返回）。
  - `ExecuteOnGameThreadWithContext`：额外绑定 `TWeakObjectPtr` 弱引用上下文，在游戏线程执行前检查对象是否仍有效，失效则跳过。
  - `ExecuteBatchOnGameThread`：把一组回调合并为一次游戏线程投递，按顺序依次执行。
  - `ExecuteOnGameThreadWithData` / `ExecuteOnGameThreadWithDataAndContext`：自动将数据值拷贝/移动到 lambda 捕获中，免去手动管理参数生命周期。

---

## 仓库与模块结构

```text
UnrealProjectDistillPlugin/                  # 插件根目录（建议放在宿主工程 Plugins/UnrealProjectDistillPlugin/）
├─ UnrealProjectDistillPlugin.uplugin        # 插件描述文件（声明依赖 AdvancedLoggingSystem）
├─ LICENSE                                  # MITNC-1.0 许可证全文
├─ README.md
├─ ConfigUtility.md                         # 配置读写 API 详细说明
├─ .gitignore
└─ Source/
   ├─ ProjectDistillPlugins/                 # 主模块（Runtime, PostEngineInit, Win64）
   │  ├─ ProjectDistillPlugins.Build.cs
   │  ├─ Public/
   │  │  ├─ ProjectDistillPlugins.h          # 模块入口（启动时确保默认配置目录/文件存在）
   │  │  └─ Utility/                         # Config / File / Common / Window / Network / GameThreadExecutor
   │  └─ Private/
   │     └─ Tests/                           # 游戏线程调度自动化测试
   ├─ ProjectDistillZXing/                   # 二维码模块（Runtime, Default, Win64）
   │  ├─ ProjectDistillZXing.Build.cs
   │  ├─ Public/ZXingUtility.h
   │  └─ Private/
   └─ ThirdParty/ZXing/                      # 随仓库附带的 ZXing-C++ v2.3.0（Win64）
      ├─ include/ZXing/                      # 头文件
      └─ lib/Win64/ZXing.lib                 # 预编译静态库（通过 .gitignore 白名单提交）
```

> **插件名与 C++ 模块名的关系**：UE 插件名为 `UnrealProjectDistillPlugin`（由 `.uplugin` 文件名决定），但 C++ 模块名仍是 `ProjectDistillPlugins` 和 `ProjectDistillZXing`。因此调用方的 `.Build.cs` 依赖、API 导出宏（`PROJECTDISTILLPLUGINS_API`、`PROJECTDISTILLZXING_API`）以及蓝图脚本路径 `/Script/ProjectDistillPlugins.*` 均使用模块名。

`ProjectDistillZXing` 单独拆成模块是因为 ZXing-C++ 需要 **C++20** 和 **开启异常**（`bEnableExceptions = true`）；这些编译选项被隔离在该模块内，不会传染给主模块或调用方。

---

## 环境要求与依赖

| 依赖项 | 要求 | 说明 |
| --- | --- | --- |
| Unreal Engine | **5.9**（`.uproject` `EngineAssociation` 对应版本） | 目前仅声明支持 **Win64** |
| C++ 工具链 | MSVC x64 + Windows SDK | `ProjectDistillZXing` 模块需支持 C++20 |
| `AdvancedLoggingSystem`（`ALS`） | 必需，已在 `.uplugin` 中声明依赖 | Fab 插件：[下载页面](https://fab.com/s/64efe02d3f99)。需放置在宿主工程的 `Plugins/AdvancedLoggingSystem/`（如 `ProjectDistill` 工程已自带）或引擎的 Marketplace 插件目录中 |
| ZXing-C++ v2.3.0 | 已内置，无需额外安装 | 仅 Win64 预编译静态库；若换引擎大版本或工具链 ABI 不兼容，需自行重编替换 `ZXing.lib` |

模块层面的依赖（已在对应 `Build.cs` 声明）：

- `ProjectDistillPlugins`：Public `Core`、`CoreUObject`、`Engine`；Private `ALS`、`ApplicationCore`、`ImageWrapper`、`OpenSSL`、`RHI`、`RenderCore`、`Slate`、`SlateCore`（`OpenSSL` 仅用于机器特征码的 SHA-256 摘要），以及 Win64 系统库 `advapi32`、`kernel32`、`ole32`、`oleaut32`、`user32`、`wbemuuid`。
- `ProjectDistillZXing`：Public `Core`、`CoreUObject`、`Engine`；Private `ALS`，并链接内置的 `ZXing.lib`。

---

## 安装与集成

### 方式一：作为 Git 子模块引入（推荐）

在宿主 Unreal 工程根目录执行：

```bash
git submodule add -b main https://github.com/RSJWY/UnrealProjectDistillPlugin.git Plugins/UnrealProjectDistillPlugin
```

之后更新插件版本：

```bash
# 更新到远端 main 最新提交
git submodule update --remote Plugins/UnrealProjectDistillPlugin
```

克隆宿主工程时别忘了拉取子模块：

```bash
git clone --recursive <你的宿主工程仓库地址>
# 已克隆但未初始化子模块时：
git submodule update --init --recursive
```

### 方式二：直接克隆

```bash
git clone https://github.com/RSJWY/UnrealProjectDistillPlugin.git Plugins/UnrealProjectDistillPlugin
```

> 目录位置说明：只要放在宿主工程 `Plugins/` 下的一级插件目录（推荐 `Plugins/UnrealProjectDistillPlugin/`）即可被 UE 自动发现。`ProjectDistillPlugins.Build.cs` 会按默认布局从模块目录向上定位宿主工程的 `<项目>/Config/ProjectConfig` 并加入打包散文件依赖；若嵌套层级与默认 `Plugins/<插件名>/` 布局不同，`Config/ProjectConfig` 的自动打包依赖将不会生效（其余功能不受影响）。

### 启用插件

在宿主工程的 `.uproject` 中启用（`AdvancedLoggingSystem` 会被本插件的依赖声明自动带起，显式写上也可以）：

```json
"Plugins": [
	{
		"Name": "AdvancedLoggingSystem",
		"Enabled": true
	},
	{
		"Name": "UnrealProjectDistillPlugin",
		"Enabled": true
	}
]
```

### 声明 C++ 模块依赖

在调用方模块的 `*.Build.cs` 中按需添加：

```csharp
// 使用配置 / 文件 / 窗口 / 通用工具 / 游戏线程调度
PublicDependencyModuleNames.Add("ProjectDistillPlugins");

// 仅在使用二维码生成（UZXingUtility）时需要
PrivateDependencyModuleNames.Add("ProjectDistillZXing");
```

---

## 日志输出（ALS）

本插件在 `.uplugin` 中声明依赖 `AdvancedLoggingSystem`，两个 C++ 模块的 `Build.cs` 均依赖 `ALS` 模块。所有内部日志统一使用 ALS 的 `JustLog` 宏输出：

```cpp
#include "ALS_Macro.h"

JustLog(ELogSeverity::Info,    FString::Printf(TEXT("Loaded config: %s"), *ConfigPath));
JustLog(ELogSeverity::Warning, TEXT("Window is only available in game mode"));
JustLog(ELogSeverity::Error,   FString::Printf(TEXT("Failed to create config file: %s"), *FullPath));
```

行为说明：

- 采用 `EPrintMode::LogOnly` 输出，不会向屏幕打印调试字符串；消息进入 UE **Output Log** 的 **`LogALS`** 日志分类（级别映射为 `Display` / `Warning` / `Error`），并带 ALS 的 `[NoContext]` 前缀标识无上下文日志。
- 由于静态工具函数与模块入口没有 `UObject` 上下文，使用的是 `JustLog`（`Context = nullptr`），因此不依赖 World，可在 `StartupModule`（`PostEngineInit`）等早期阶段安全调用，也不会触发 ALS 的按 World 写文件日志。
- 调用方自身代码如需打日志，可继续使用 UE 原生的 `UE_LOG` 或 ALS 的宏，二者互不冲突。

---

## C++ 使用示例

```cpp
#include "Utility/ConfigUtility.h"
#include "Utility/CommonUtility.h"
#include "Utility/WindowUtility.h"
#include "Utility/NetworkUtility.h"
#include "Utility/FGameThreadExecutorUtility.h"
#include "ZXingUtility.h"
#include "Async/Async.h"

// 1. 默认配置文件（<项目>/Config/ProjectConfig/ProjectConfig.ini）读写
FString PlayerName = UConfigUtility::GetDefaultConfigString(TEXT("Player"), TEXT("Name"), TEXT("Guest"));
UConfigUtility::SetDefaultConfigString(TEXT("Player"), TEXT("Name"), TEXT("Alice"));

// 2. 自定义配置文件读写与批量落盘（相对路径自动基于 Config/ProjectConfig/ 解析）
UConfigUtility::SetFlushOnWrite(false);
UConfigUtility::SetConfigInt(TEXT("Video/Settings.ini"), TEXT("Graphics"), TEXT("ResWidth"), 1920);
UConfigUtility::SetConfigInt(TEXT("Video/Settings.ini"), TEXT("Graphics"), TEXT("ResHeight"), 1080);
UConfigUtility::FlushConfig(TEXT("Video/Settings.ini"));
UConfigUtility::SetFlushOnWrite(true);

// 3. 区分「键不存在」和「键存在但值为默认值」
int32 ResWidth = 0;
EConfigOutcome Outcome = EConfigOutcome::NotFound;
UConfigUtility::TryGetConfigInt(TEXT("Video/Settings.ini"), TEXT("Graphics"), TEXT("ResWidth"), ResWidth, Outcome);
if (Outcome == EConfigOutcome::Found) { /* 确实读到了配置 */ }

// 4. 图片字节转纹理与二维码（必须在游戏线程调用；返回的纹理由调用方持有）
// const TArray<uint8>& ImageBytes = ...;
// UTexture2D* Texture = UCommonUtility::ConvertBytesToTexture2D(ImageBytes);
UTexture2D* QRTexture = nullptr;
if (UZXingUtility::GenerateQRCode(TEXT("https://example.com"), 256, 256, 4, QRTexture))
{
    // 使用 QRTexture
}

// 5. 工作线程投递任务回游戏线程（带弱引用上下文与数据拷贝）
// 弱引用建议在游戏线程创建后再交给后台任务
const TWeakObjectPtr<const UObject> WeakContext; // 填入实际的 TWeakObjectPtr<const UObject>(SomeObject)
Async(EAsyncExecution::Thread, [WeakContext]()
{
    FGameThreadExecutorUtility::ExecuteOnGameThreadWithDataAndContext(
        WeakContext,
        FString(TEXT("Result")),
        [](const FString& Data)
        {
            // 此处已在游戏线程执行，且 WeakContext 若仍存活可安全使用
        });
});

// 6. URL 校验与硬件信息（硬件查询首次可能短暂阻塞，建议低频调用）
bool bValid = UNetworkUtility::IsValidWebURL(TEXT("http://127.0.0.1:8188/api/prompt"));
FString MachineCode = UCommonUtility::GetMachineCode();

// 7. 游戏内窗口控制（编辑器模式下除 PopUpWindow 外会跳过并输出 Warning）
if (!UCommonUtility::IsEditorMode())
{
    UWindowUtility::SetWindowOnTop(true);
}
```

> **线程安全提醒**：`GConfig` 配置读写、纹理创建以及二维码生成均**只在游戏线程调用**。后台线程需要更新配置或生成纹理时，请通过 `FGameThreadExecutorUtility` 投递回游戏线程。

---

## 运行时配置与打包说明

1. **默认配置目录**：`<项目>/Config/ProjectConfig/`，默认配置文件为 `ProjectConfig.ini`。
   - `ProjectDistillPlugins` 模块加载（`PostEngineInit`）时会检查目录和默认配置文件，缺失时自动创建（创建成功写 Info 日志，失败写 Error 日志）。
   - 自定义配置相对路径同样从该目录解析，例如 `GetConfigString(TEXT("Network.ini"), ...)` 对应 `<项目>/Config/ProjectConfig/Network.ini`。
2. **以散文件（NonUFS）随包发布**：
   - `ProjectDistillPlugins.Build.cs` 会把 `<宿主项目>/Config/ProjectConfig/**` 加入 `RuntimeDependencies`，使这些 `.ini` 以散文件形式复制到打包目录，方便游戏发布后外部直接修改。
   - **宿主工程还需要手动配合 `DefaultGame.ini`**：在 `[Staging]` 节中为每个随包 ini 添加 `+DisallowedConfigFiles`，阻止 UAT 先把它们当作引擎配置打进 `.pak`（打进 pak 后会覆盖或遮蔽包外散文件的修改）：

     ```ini
     [Staging]
     ; 前缀 <项目文件夹名> 按实际宿主工程目录填写（例如 ProjectDistill/Config/...）
     +DisallowedConfigFiles=<项目文件夹名>/Config/ProjectConfig/ProjectConfig.ini
     +DisallowedConfigFiles=<项目文件夹名>/Config/ProjectConfig/Video/Settings.ini
     ```

3. 更完整的配置 API（路径规范化、`bAutoFlush`、单行数组格式、`EConfigOutcome` 语义）见 [ConfigUtility.md](ConfigUtility.md)。

---

## 自动化测试

仓库内置了游戏线程调度的自动化测试（`Source/ProjectDistillPlugins/Private/Tests/GameThreadExecutorUtilityTests.cpp`）。编译并打开宿主工程编辑器后，在 **Output Log** 底部命令框输入：

```text
Automation RunTests ProjectDistill.Utilities.GameThreadExecutor
```

---

## 参与开发（在 ProjectDistill 宿主工程中）

本插件日常在宿主开发工程 [ProjectDistill](https://github.com/RSJWY/ProjectDistill) 中开发和验证：

1. 克隆宿主工程并初始化子模块：
   ```bash
   git clone --recursive https://github.com/RSJWY/ProjectDistill.git
   ```
2. 直接在 `ProjectDistill/Plugins/UnrealProjectDistillPlugin/` 目录下修改代码、编译 `ProjectDistillEditor` 并在编辑器中验证。
3. **提交与推送要在子模块目录内进行**（它有自己的 `.git`，提交会直接落在本仓库）：
   ```bash
   cd Plugins/UnrealProjectDistillPlugin
   git checkout main
   git add -A
   git commit -m "feat: ..."
   git push origin main
   ```
4. 回到宿主工程根目录，按需提交主仓库的子模块指针更新（`git add Plugins/UnrealProjectDistillPlugin && git commit`），以锁定主工程引用的插件版本。

---

## 其他注意事项

- **不要同时保留重复的同名模块副本**：如果宿主工程中还有其他插件暴露 `ProjectDistillPlugins` 或 `ProjectDistillZXing` 模块（例如本仓库拆分前仍直接放在 `Plugins/` 下的旧插件副本），会造成 UBT 模块重名冲突，请只保留一份。
- **硬件信息接口是只读的**：`GetMacAddressInfo()`、`GetBOISInfo()`（沿用原有拼写）等仅做本机硬件信息读取，`GetMachineCode()` 只做本地摘要计算，均不联网、不做授权校验。

---

## 许可证

本项目代码与文档采用 [**MIT + NO CLAUDE License（MITNC-1.0）**](LICENSE) 授权，SPDX 标识为 `LicenseRef-MITNC-1.0`。

- 许可证文本采用 [`the-shop/mitnc`](https://github.com/the-shop/mitnc) 仓库冻结的 [`versions/MITNC-1.0/LICENSE`](https://github.com/the-shop/mitnc/blob/main/versions/MITNC-1.0/LICENSE)，版权归属于 `Copyright (c) 2026 RSJWY`。
- **授权范围**：对除 `Excluded Party` 之外的所有个人与实体，授予 MIT 风格的自由使用、复制、修改、发布、分发、再许可和销售等权利；商业使用同样允许。
- **排除对象**：`Excluded Party` 指 Anthropic, PBC 及其关联方、代表其行事的员工/承包商/代理，以及其拥有或控制的爬虫、训练/评估流水线、模型与产品（如 Claude 等，完整定义见 [LICENSE](LICENSE) 第 2 节）。本许可证同时对排除对象保留全部文本与数据挖掘（TDM）权利（含欧盟指令 EU 2019/790 第 4(3) 条）。
- **再分发要求**：副本或实质性部分须包含版权通知、许可通知以及许可证第 2 节内容，且下游衍生作品须继续受第 2 节约束（许可证第 1 节）。
- **性质说明**：MITNC-1.0 属于 **source-available（源码可用）** 许可证，因针对特定主体作出排除而不符合 OSI 开源定义；GitHub 会将其显示为 `Other` / 自定义许可证。

### 第三方组件许可

`Source/ThirdParty/ZXing/` 下的 ZXing-C++ 头文件及预编译 `ZXing.lib` 为第三方组件，遵循其上游许可证（**Apache-2.0**，各头文件已带 `SPDX-License-Identifier: Apache-2.0` 及版权行）。该部分代码**不适用**本项目的 MITNC-1.0 许可证；使用和再分发时请保留其原有的版权声明与许可证文本。
