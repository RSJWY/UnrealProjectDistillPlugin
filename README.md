# ProjectDistillPlugins

ProjectDistill 的运行时通用插件，代码从
`E:\Unreal\PluginsDevProject\Plugins\ProjectPlugins` 迁移并适配 UE 5.9：

- `UConfigUtility` / `UFileUtility`：基于 `GConfig` 的 `.ini` 读写、配置目录定位与自定义配置文件创建。
- `UWindowUtility`：窗口置顶、系统消息框、按标题设置窗口位置/尺寸、调整 UE 窗口、模拟单击、将 UE 窗口带到前台。
- `UCommonUtility`：编辑器模式判断、文本读取、硬件标识读取、UTF-8/十六进制转换、图片字节转纹理。
- `UNetworkUtility`：HTTP(S) URL 校验。
- `UZXingUtility`：基于 ZXing-C++ 的二维码生成，输出 `UTexture2D`（位于独立的 `ProjectDistillZXing` 模块）。

**没有迁移授权功能**：本插件不包含 `ULicenseUtility`、授权内容解析/验签、授权文件、授权缓存、
授权到期判断或联网校时，也没有任何授权检查入口。原 `LicenseUtility` 中读取硬件的两个功能
`GetSystemMachineGuid()`、`GetMachineCode()` 已并入 `UCommonUtility`，只读硬件标识/生成特征码，
不参与授权校验；`GetMacAddressInfo()`、`GetBOISInfo()`、`GetBaseBoardInfo()` 也保留。

未迁移 BOS、ComfyUI、Quality 等功能；ZXing 二维码生成已迁移为独立的 `ProjectDistillZXing` 模块（见下文）。
本插件依赖 `AdvancedLoggingSystem`（ALS）插件，`.uplugin` 已声明该插件依赖；所有日志统一通过 ALS 的 `JustLog` 宏输出。

## 目录结构

```
UnrealProjectDistillPlugin/             # 作为子模块位于宿主工程 Plugins/UnrealProjectDistillPlugin/
├─ UnrealProjectDistillPlugin.uplugin
├─ README.md
├─ .gitignore
├─ ConfigUtility.md                      # 配置读写 API 说明
└─ Source/
   ├─ ProjectDistillPlugins/
   │  ├─ ProjectDistillPlugins.Build.cs
   │  ├─ Public/
   │  │  ├─ ProjectDistillPlugins.h      # 模块入口（FProjectDistillPluginsModule）
   │  │  └─ Utility/
   │  │     ├─ CommonUtility.h            # UCommonUtility（含硬件标识读取）
   │  │     ├─ ConfigUtility.h            # UConfigUtility / EConfigOutcome
   │  │     ├─ FileUtility.h              # UFileUtility
   │  │     ├─ NetworkUtility.h           # UNetworkUtility
   │  │     └─ WindowUtility.h            # UWindowUtility
   │  └─ Private/
   │     ├─ ProjectDistillPlugins.cpp     # 启动时确保配置目录和默认配置文件存在
   │     └─ Utility/
   │        ├─ CommonUtility.cpp
   │        ├─ ConfigUtility.cpp
   │        ├─ FileUtility.cpp
   │        ├─ NetworkUtility.cpp
   │        └─ WindowUtility.cpp
   ├─ ProjectDistillZXing/
   │  ├─ ProjectDistillZXing.Build.cs
   │  ├─ Public/
   │  │  └─ ZXingUtility.h                # UZXingUtility
   │  └─ Private/
   │     ├─ ProjectDistillZXingModule.cpp
   │     └─ ZXingUtility.cpp
   └─ ThirdParty/ZXing/                   # ZXing-C++ v2.3.0（Win64）
      ├─ include/ZXing/                   # 第三方头文件
      └─ lib/Win64/ZXing.lib              # 预编译静态库
```

相关文件（插件外）：

- `Config/ProjectConfig/ProjectConfig.ini`：项目运行时配置的默认文件（模板），随项目一起维护。
- `ProjectDistill.uproject`：已启用 `UnrealProjectDistillPlugin` 和 `AdvancedLoggingSystem`。
- `Config/DefaultGame.ini`：`[Staging]` 中已把 `ProjectConfig.ini` 加入 `+DisallowedConfigFiles`。

## 集成到宿主项目

1. 确保宿主项目中已具备 `AdvancedLoggingSystem` 插件（如 `Plugins/AdvancedLoggingSystem`，或在引擎插件目录中）。
2. 以子模块方式拉取本插件到 `Plugins/UnrealProjectDistillPlugin`：
   `git submodule add -b main https://github.com/RSJWY/UnrealProjectDistillPlugin.git Plugins/UnrealProjectDistillPlugin`
3. 在宿主 `.uproject` 的 `Plugins` 中启用 `UnrealProjectDistillPlugin`（`AdvancedLoggingSystem` 会由插件依赖自动启用，也可显式声明）。
4. C++ 调用方在 `.Build.cs` 中依赖模块 `ProjectDistillPlugins` 或 `ProjectDistillZXing`（模块名未随插件改名而变化）。

## 模块依赖

- 插件级依赖：`AdvancedLoggingSystem`（`.uplugin` `Plugins` 字段，自动启用并保证先于本插件加载）。
- `ProjectDistillPlugins` Public：`Core`、`CoreUObject`、`Engine`（公共头文件使用 `UTexture2D` / `UTexture2DDynamic` 等类型）。
- `ProjectDistillPlugins` Private：`ALS`、`ApplicationCore`、`ImageWrapper`、`OpenSSL`、`RHI`、`RenderCore`、`Slate`、`SlateCore`。
  - `ALS` 用于在 `.cpp` 中通过 `JustLog` 输出日志（`ELogSeverity::Info` / `Warning` / `Error`）。
  - `OpenSSL` 仅用于机器特征码的 SHA-256 摘要；没有引入 `HTTP` / `Json` 等授权校验依赖。
- Win64 系统库：`advapi32`、`kernel32`、`ole32`、`oleaut32`、`user32`、`wbemuuid`。

`ProjectDistillZXing` 模块（ZXing 二维码生成）：

- Public：`Core`、`CoreUObject`、`Engine`；Private：`ALS`。
- 仅支持 Win64；使用 C++20 并开启异常（`CppStandard = CppStandardVersion.Cpp20`、`bEnableExceptions = true`），
  因此保持为独立模块，不把这些编译选项带到 `ProjectDistillPlugins` 主模块。
- 链接随仓库提交的预编译静态库 `Source/ThirdParty/ZXing/lib/Win64/ZXing.lib`（ZXing-C++ v2.3.0），
  头文件位于 `Source/ThirdParty/ZXing/include/ZXing`。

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

蓝图节点则不需要这一步，启用插件后直接搜索 `Config Utility`、`Common Utility`、
`Window Utility`、`Network Utility` 分类下的节点即可；二维码节点在 `ZXing|Generation` 分类下。
调用 `UZXingUtility` 的 C++ 模块需要额外添加 `PublicDependencyModuleNames.Add("ProjectDistillZXing");`。

```cpp
#include "Utility/ConfigUtility.h"
#include "Utility/CommonUtility.h"
#include "Utility/NetworkUtility.h"
#include "Utility/WindowUtility.h"
#include "ZXingUtility.h"

// 配置
FString PlayerName = UConfigUtility::GetDefaultConfigString(TEXT("Player"), TEXT("Name"), TEXT("Guest"));
UConfigUtility::SetDefaultConfigString(TEXT("Player"), TEXT("Name"), TEXT("Alice"));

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

// 硬件标识（仅读取硬件/生成特征码，不做授权校验）
FString MachineGuid = UCommonUtility::GetSystemMachineGuid();
FString MachineCode = UCommonUtility::GetMachineCode();
FString BiosSerial = UCommonUtility::GetBOISInfo();

// URL 校验
if (UNetworkUtility::IsValidWebURL(TEXT("http://127.0.0.1:8188/api/prompt"))) { /* ... */ }

// 窗口（仅 Game 模式；编辑器下会跳过并写 Warning）
if (!UCommonUtility::IsEditorMode())
{
    UWindowUtility::SetWindowOnTop(true);
}

// 二维码：成功时 OutTexture 为新建的 Transient UTexture2D，由调用方持有
UTexture2D* QRTexture = nullptr;
if (UZXingUtility::GenerateQRCode(TEXT("https://example.com"), 256, 256, 4, QRTexture))
{
    // 使用 QRTexture
}
```

## 工具库说明

### WindowUtility（Windows 窗口）

头文件：`Public/Utility/WindowUtility.h`。

| 函数 | 说明 |
| --- | --- |
| `SetWindowOnTop(bool)` | 设置当前游戏窗口置顶 / 取消置顶。 |
| `PopUpWindow(MsgType, Title, Message)` | 系统消息框，返回 `EAppReturnType::Type`。修正了旧实现把标题和正文传反的问题。 |
| `SetWindowPosition(Title, X, Y, Width, Height)` | 按标题查找正在运行的程序窗口，移动到指定坐标和尺寸并置顶。 |
| `ResizeWindow(X, Y, Width, Height)` | 通过 `SWindow::ReshapeWindow` 调整 UE 窗口位置与大小。 |
| `SimMouseClickEvent()` | 发送一次完整的鼠标左键单击（按下 + 释放），不会像旧实现那样只按下不释放。 |
| `BringUEWindowToFront()` | 最小化/还原并尝试把 UE 窗口带到前台获取焦点。 |

除 `PopUpWindow` 外，窗口操作在编辑器模式下会直接返回并写 Warning。`Title` 改用 Unicode
`FindWindowW`，中文窗口标题可用。

### CommonUtility（通用 / 硬件标识）

头文件：`Public/Utility/CommonUtility.h`。

- 基础：`IsEditorMode()`、`ReadText(Path)`。
- 硬件标识：`GetMacAddressInfo()`、`GetBOISInfo()`、`GetBaseBoardInfo()`、`GetSystemMachineGuid()`、`GetMachineCode()`。
- 字节/十六进制：`BytesToStringUtf8`、`StringToBytesUtf8`、`BytesToHex`、`HexToBytes`、`HexToInt`。
- 图片转纹理：`CreateTextureFromBytes` → `UTexture2DDynamic*`；`ConvertBytesToTexture2D` → `UTexture2D*`。
  两个接口都必须在游戏线程调用，空数据 / 非法格式 / 非法尺寸会记录错误并返回 `nullptr`。

硬件读取细节：

- `GetSystemMachineGuid()`：从 `HKLM\SOFTWARE\Microsoft\Cryptography` 读取 `MachineGuid`，失败回退 `FPlatformMisc::GetDeviceId()`。
- `GetMachineCode()`：与旧 `ULicenseUtility::GetMachineCode()` **算法和盐值保持一致**，以便已有设备特征码继续匹配：
  `SHA-256(MachineGuid + 核心数 + CPU Brand + C 盘卷序列号 + "MySecretGameSalt_2024")`，
  取十六进制前 16 位并转大写。
- `GetBOISInfo()` / `GetBaseBoardInfo()`：旧实现调用 `wmic.exe`，新版 Windows 已移除 WMIC，
  因此改为直接通过 WMI COM 查询 `Win32_BIOS.SerialNumber` / `Win32_BaseBoard.SerialNumber`，
  不再启动外部命令行进程。`GetBOISInfo` 的函数名/节点名沿用旧拼写。
- 硬件查询可能短暂阻塞调用线程（尤其是首次 WMI 查询）；不要每帧调用。只读取硬件信息，
  不联网、不读写授权文件。

说明：`ReadText` 沿用旧语义，读取 `<项目>/Config/` 下的相对路径（例如 `ProjectConfig/ProjectConfig.ini`）；
打包后若目录不存在会记录 Warning 并返回空字符串。

### NetworkUtility（URL 校验）

头文件：`Public/Utility/NetworkUtility.h`。

- `IsValidWebURL(URL)`：协议仅允许 `http://` / `https://`（不区分大小写），要求有效主机名，
  可选端口范围 `1-65535`；支持 `localhost`、IPv4、方括号 IPv6、路径/查询串/片段与结尾斜杠。
- 拒绝空白/控制字符、未编码的引号/尖括号/反斜杠/花括号等特殊字符、缺失主机名、非法端口、非法 IPv4、连续点、以连字符开头/结尾的标签。
- 修复了旧实现实际上会拒绝 `http://127.0.0.1:8188` 等常见地址的问题；不再依赖 `HTTP` 模块。

### ConfigUtility / FileUtility

完整 API 说明见 `ConfigUtility.md`。要点：所有函数都是 `UBlueprintFunctionLibrary` 的
`BlueprintPure` / `BlueprintCallable`，配置读写基于 `GConfig`，只在游戏线程调用。

### ZXingUtility（二维码生成）

头文件：`Source/ProjectDistillZXing/Public/ZXingUtility.h`。

| 函数 | 说明 |
| --- | --- |
| `GenerateQRCode(Content, Width, Height, Margin, OutTexture)` | 以 UTF-8 编码内容生成二维码，返回是否成功；成功时 `OutTexture` 为新建的 Transient `UTexture2D`（`TF_Nearest`、sRGB），失败时为 `nullptr`。 |

- `Width` / `Height` 即输出纹理尺寸，ZXing 会按二维码模块数取整模块像素并居中绘制；`Margin` 是
  静区（quiet zone）的最小像素宽度（ZXing-cpp 的 margin 以像素计，不是模块数），实际静区会因
  取整与居中略大。内容为空、宽高非正或生成异常时返回 `false` 并写错误日志。
- 节点为 BlueprintCallable，分类 `ZXing|Generation`；请在游戏线程调用，返回的纹理由调用方持有并负责生命周期。
- 依赖位于 `Source/ThirdParty/ZXing` 的 ZXing-C++ v2.3.0 头文件与 Win64 静态库；静态库通过
  `.gitignore` 的白名单随源码一起提交。

## 使用注意

1. **新文件会自动创建并真正落盘**：`Set*` 写入前会自动补齐缺失的父目录、创建空文件，并通过
   `GConfig->LoadFile` 以可保存的方式载入该文件，再写入并 `Flush`。迁移时修复了 UE 5.9 下的一个坑：
   `GConfig` 懒加载的外部 ini 会被标记为 `NoSave`，原版直接 `Set*` + `Flush` 只改内存、不落盘，
   重启后丢失。`UFileUtility::CreateCustomConfigFile(TEXT("Video/Settings.ini"))` 仍可用于单独预先创建目录和空文件。
2. **写入是自动落盘的**：`bAutoFlush` 默认为 `true`，每次 `Set*` 都会 `Flush`；
   批量写入时用 `SetFlushOnWrite(false)` + `FlushConfig()` 减少磁盘 IO。该开关是进程级全局状态。
3. **配置读写只在游戏线程调用**：底层依赖 `GConfig` 的内存缓存，不是线程安全的。
4. **读取会先检查文件存在**：文件不存在时 `Get*` 返回默认值、`TryGet*` 返回 `NotFound`。
   文件存在但 Key 不存在时，`Get*` 返回传入的 `Default`。
5. **打包**：`ProjectDistillPlugins.Build.cs` 通过 `RuntimeDependencies` 把 `Config/ProjectConfig/**`
   作为散文件（NonUFS）发布；`DefaultGame.ini` 的 `+DisallowedConfigFiles` 阻止 UAT 把它当普通
   引擎配置打进 pak。以后在 `Config/ProjectConfig` 下新增 `.ini` 时，记得同步往
   `+DisallowedConfigFiles` 里加一行，否则新文件可能被打进 pak 而无法在包外修改。
6. **纹理**：`CreateTextureFromBytes` / `ConvertBytesToTexture2D` 使用 `ImageWrapper` 自动识别图片格式，
   解码为 BGRA8 后创建纹理；请只在游戏线程调用，返回的纹理对象由调用方持有。

## 与旧插件（ProjectPlugins）的差异

| 项目 | 旧 ProjectPlugins | 新 ProjectDistillPlugins |
| --- | --- | --- |
| 模块名 / API 宏 | `ProjectPlugins` / `PROJECTPLUGINS_API` | `ProjectDistillPlugins` / `PROJECTDISTILLPLUGINS_API` |
| ZXing 模块 / API 宏 | `ProjectPluginsZXing` / `PROJECTPLUGINSZXING_API` | `ProjectDistillZXing` / `PROJECTDISTILLZXING_API` |
| 日志 | ALS `JustLog`、`ProjectPluginsLog` | ALS `JustLog`（依赖 `AdvancedLoggingSystem` 插件） |
| 蓝图类路径 | `/Script/ProjectPlugins.*` | `/Script/ProjectDistillPlugins.*` |
| 函数 / 节点名称 | — | 保持旧命名（以各头文件为准），仅修正文档中提到的实现问题 |
| 配置目录 | `<项目>/Config/ProjectConfig/` | 相同 |
| 配置写入落盘 | 文件不存在时静默写失败；UE 5.9 下懒加载的外部 ini 不可保存 | `Set*` 自动建文件，`LoadFile` 建立可保存分支，实测可跨进程读回 |
| 授权 | `ULicenseUtility`：验签、到期、机器码、时间校准 | 不迁移授权逻辑；只保留 `GetSystemMachineGuid` / `GetMachineCode` 到 `UCommonUtility` |
| 硬件序列号 | 隐藏调用 `wmic.exe` | WMI COM 直接查询，不依赖已移除的 WMIC |
| 图片 / 二维码 | `CommonUtility` 引用了未使用的 ZXing 头；`UZXingUtility` 在 `ProjectPluginsZXing` 模块 | `CommonUtility` 不再引用 ZXing；`UZXingUtility` 迁移到独立的 `ProjectDistillZXing` 模块，实现与 ZXing-C++ v2.3.0 静态库保持一致 |

注意：旧 ProjectPlugins 里的 README 中 `NormalizeConfigIniPath`、`ConfigFileFlush`、`ReadIniByPathString`
等名称是过时文档；本插件沿用当前代码里真实存在的 `NormalizeConfigPath`、`FlushConfig`、
`SetFlushOnWrite`、`GetConfigString` 等命名。

不要在同一宿主工程里同时启用旧的 `ProjectPlugins` 与本插件：两个模块会有同名的 `UConfigUtility` / `UCommonUtility` 等类。
