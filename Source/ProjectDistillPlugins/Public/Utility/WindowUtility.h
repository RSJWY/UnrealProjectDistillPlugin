// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "WindowUtility.generated.h"

/**
 * Windows 窗口工具库。
 *
 * 除 PopUpWindow 外，其余窗口操作只在非编辑器（Game）模式下生效。
 */
UCLASS()
class PROJECTDISTILLPLUGINS_API UWindowUtility : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * 设置当前游戏窗口是否置顶。
	 * @param StayOnTop 是否置顶
	 */
	UFUNCTION(BlueprintCallable, Category = "WindowUtility")
	static void SetWindowOnTop(bool StayOnTop);

	/**
	 * 弹出系统级消息框。
	 * @param MsgType 消息类型
	 * @param Title 标题
	 * @param Message 消息内容
	 * @return 用户点击的按钮
	 */
	UFUNCTION(BlueprintCallable, Category = "WindowUtility", meta = (AutoCreateRefTerm = "MsgType,Title,Message"))
	static EAppReturnType::Type PopUpWindow(const EAppMsgType::Type& MsgType, const FString& Title, const FString& Message);

	/**
	 * 按窗口标题查找正在运行的程序窗口，并设置它的位置和尺寸。
	 * @param Title 目标窗口标题
	 * @param X 窗口左上角 X 坐标
	 * @param Y 窗口左上角 Y 坐标
	 * @param Width 窗口宽度
	 * @param Height 窗口高度
	 */
	UFUNCTION(BlueprintCallable, Category = "WindowUtility", meta = (DisplayName = "Set Window Position", Keywords = "SupperTools Set Window Position"))
	static void SetWindowPosition(FString Title, int32 X, int32 Y, int32 Width, int32 Height);

	/**
	 * 调整 UE 主窗口的位置和尺寸。
	 * @param WinX 窗口 X 坐标
	 * @param WinY 窗口 Y 坐标
	 * @param ResX 窗口宽度
	 * @param ResY 窗口高度
	 */
	UFUNCTION(BlueprintCallable, Category = "WindowUtility", meta = (DisplayName = "Resize Window", Keywords = "Resize Window"))
	static void ResizeWindow(int32 WinX, int32 WinY, int32 ResX, int32 ResY);

	/**
	 * 模拟一次鼠标左键单击（按下并释放）。
	 */
	UFUNCTION(BlueprintCallable, meta = (DisplayName = "Sim Mouse Click Event", Keywords = "Sim Mouse Clicked Event"), Category = "WindowUtility")
	static void SimMouseClickEvent();

	/**
	 * 将 UE 主窗口带到前台并尝试获取焦点。
	 */
	UFUNCTION(BlueprintCallable, Category = "WindowUtility")
	static void BringUEWindowToFront();
};
