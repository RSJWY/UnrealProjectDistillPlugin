// Fill out your copyright notice in the Description page of Project Settings.

#include "Utility/WindowUtility.h"
#include "ALS_Macro.h"

#include "ProjectDistillPlugins.h"
#include "Utility/CommonUtility.h"

#include "Engine/GameEngine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Windows/WindowsWindow.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include <winuser.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

void UWindowUtility::SetWindowOnTop(bool StayOnTop)
{
	if (UCommonUtility::IsEditorMode())
	{
		JustLog(ELogSeverity::Warning, FString(TEXT("[WindowUtility] SetWindowOnTop is only available in game mode")));
		return;
	}

	if (GEngine == nullptr || GEngine->GameViewport == nullptr)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[WindowUtility] GEngine or GameViewport is null")));
		return;
	}

	const TSharedPtr<SWindow> Window = GEngine->GameViewport->GetWindow();
	if (!Window.IsValid())
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[WindowUtility] Game viewport window is not valid")));
		return;
	}

	const TSharedPtr<FGenericWindow> NativeWindow = Window->GetNativeWindow();
	if (!NativeWindow.IsValid())
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[WindowUtility] Failed to get native window pointer")));
		return;
	}

	const HWND Handle = static_cast<HWND>(NativeWindow->GetOSWindowHandle());
	if (Handle == nullptr)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[WindowUtility] Failed to get OS window handle")));
		return;
	}

	if (!::SetWindowPos(
			Handle,
			StayOnTop ? HWND_TOPMOST : HWND_NOTOPMOST,
			0,
			0,
			0,
			0,
			SWP_NOSIZE | SWP_NOMOVE))
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[WindowUtility] SetWindowPos failed with error code: %lu"), static_cast<unsigned long>(::GetLastError())));
	}
}

EAppReturnType::Type UWindowUtility::PopUpWindow(const EAppMsgType::Type& MsgType, const FString& Title, const FString& Message)
{
	// FPlatformMisc::MessageBoxExt 的参数顺序为 (类型, 正文, 标题)。
	return FPlatformMisc::MessageBoxExt(MsgType, *Message, *Title);
}

void UWindowUtility::SetWindowPosition(FString Title, int32 X, int32 Y, int32 Width, int32 Height)
{
	if (UCommonUtility::IsEditorMode())
	{
		JustLog(ELogSeverity::Warning, FString(TEXT("[WindowUtility] SetWindowPosition is only available in game mode")));
		return;
	}
	if (GEngine == nullptr || GEngine->GameViewport == nullptr)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[WindowUtility] GEngine or GameViewport is null")));
		return;
	}
	if (Title.IsEmpty() || Width <= 0 || Height <= 0)
	{
		JustLog(ELogSeverity::Warning, FString::Printf(TEXT("[WindowUtility] Invalid SetWindowPosition arguments: Title='%s', Size=%dx%d"), *Title, Width, Height));
		return;
	}

	const HWND Handle = ::FindWindowW(nullptr, *Title);
	if (Handle == nullptr)
	{
		JustLog(ELogSeverity::Warning, FString::Printf(TEXT("[WindowUtility] Window not found: %s"), *Title));
		return;
	}

	if (!::SetWindowPos(Handle, HWND_TOPMOST, X, Y, Width, Height, SWP_SHOWWINDOW))
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[WindowUtility] SetWindowPos failed for '%s' with error code: %lu"), *Title, static_cast<unsigned long>(::GetLastError())));
		return;
	}

	const TSharedPtr<SWindow> GameWindow = GEngine->GameViewport->GetWindow();
	if (GameWindow.IsValid())
	{
		GameWindow->SetIndependentViewportSize(FVector2D(Width, Height));
	}

	JustLog(ELogSeverity::Info, FString::Printf(TEXT("[WindowUtility] Adjusted window '%s': pos [%d, %d], size [%d x %d]"), *Title, X, Y, Width, Height));
}

void UWindowUtility::ResizeWindow(int32 WinX, int32 WinY, int32 ResX, int32 ResY)
{
	if (UCommonUtility::IsEditorMode())
	{
		JustLog(ELogSeverity::Warning, FString(TEXT("[WindowUtility] ResizeWindow is only available in game mode")));
		return;
	}

	UGameEngine* Engine = Cast<UGameEngine>(GEngine);
	if (Engine == nullptr)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[WindowUtility] GEngine is not a UGameEngine, cannot resize window")));
		return;
	}

	const TSharedPtr<SWindow> Window = Engine->GameViewportWindow.Pin();
	if (!Window.IsValid())
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[WindowUtility] Game viewport window is not valid, cannot resize window")));
		return;
	}

	JustLog(ELogSeverity::Info, FString::Printf(TEXT("[WindowUtility] Adjusting game window: pos [%d, %d], size [%d x %d]"), WinX, WinY, ResX, ResY));
	Window->ReshapeWindow(FVector2D(WinX, WinY), FVector2D(ResX, ResY));
}

void UWindowUtility::SimMouseClickEvent()
{
	INPUT Inputs[2] = {};
	Inputs[0].type = INPUT_MOUSE;
	Inputs[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
	Inputs[1].type = INPUT_MOUSE;
	Inputs[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;

	const UINT InputCount = static_cast<UINT>(UE_ARRAY_COUNT(Inputs));
	if (::SendInput(InputCount, Inputs, sizeof(INPUT)) != InputCount)
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("[WindowUtility] SendInput failed with error code: %lu"), static_cast<unsigned long>(::GetLastError())));
	}
}

void UWindowUtility::BringUEWindowToFront()
{
	if (UCommonUtility::IsEditorMode())
	{
		JustLog(ELogSeverity::Warning, FString(TEXT("[WindowUtility] BringUEWindowToFront is only available in game mode")));
		return;
	}

	const TSharedPtr<SWindow> MainWindow = FSlateApplication::Get().GetActiveTopLevelWindow();
	if (!MainWindow.IsValid())
	{
		JustLog(ELogSeverity::Warning, FString(TEXT("[WindowUtility] Active top-level window not found")));
		return;
	}

	const TSharedPtr<FWindowsWindow> NativeWindow = StaticCastSharedPtr<FWindowsWindow>(MainWindow->GetNativeWindow());
	if (!NativeWindow.IsValid())
	{
		JustLog(ELogSeverity::Warning, FString(TEXT("[WindowUtility] Failed to get native window handle")));
		return;
	}

	const HWND WindowHandle = static_cast<HWND>(NativeWindow->GetOSWindowHandle());
	if (!::IsWindow(WindowHandle))
	{
		JustLog(ELogSeverity::Warning, FString(TEXT("[WindowUtility] Window handle is invalid")));
		return;
	}

	// 先最小化再还原，并关联前台线程，尽量提高 SetForegroundWindow 在 Windows 焦点限制下的成功率。
	::ShowWindow(WindowHandle, SW_MINIMIZE);
	::ShowWindow(WindowHandle, SW_RESTORE);

	const DWORD WindowThreadId = ::GetWindowThreadProcessId(WindowHandle, nullptr);
	const DWORD CurrentThreadId = ::GetCurrentThreadId();
	const bool bAttached = WindowThreadId != CurrentThreadId
		&& ::AttachThreadInput(CurrentThreadId, WindowThreadId, Windows::TRUE);

	::SetForegroundWindow(WindowHandle);
	::SetActiveWindow(WindowHandle);
	::BringWindowToTop(WindowHandle);

	if (bAttached)
	{
		::AttachThreadInput(CurrentThreadId, WindowThreadId, Windows::FALSE);
	}

	JustLog(ELogSeverity::Info, FString(TEXT("[WindowUtility] Requested focus for the UE window")));
}
