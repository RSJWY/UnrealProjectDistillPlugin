#pragma once

#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateBrush.h"

class USceneLoadingSettings;
class UTexture2D;

class SSceneLoadingScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSceneLoadingScreen) {}
		SLATE_ARGUMENT(const USceneLoadingSettings*, Settings)
		SLATE_ARGUMENT(UTexture2D*, Background)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
private:
	FSlateBrush BackgroundBrush;
};
