#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ZXingUtility.generated.h"

class UTexture2D;

UCLASS()
class PROJECTDISTILLZXING_API UZXingUtility : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** 用 ZXing 生成二维码，返回一张新的 Transient UTexture2D（仅游戏线程调用）。 */
	UFUNCTION(BlueprintCallable, Category = "ZXing|Generation")
	static bool GenerateQRCode(FString Content, int32 Width, int32 Height, int32 Margin, UTexture2D*& OutTexture);
};
