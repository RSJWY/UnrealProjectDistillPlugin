#include "Scene/SSceneLoadingScreen.h"
#include "Scene/SceneLoadingSettings.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Text/STextBlock.h"

void SSceneLoadingScreen::Construct(const FArguments& Args)
{
	const USceneLoadingSettings& Settings = *Args._Settings;
	BackgroundBrush.DrawAs = ESlateBrushDrawType::Image;
	BackgroundBrush.SetResourceObject(Args._Background);
	BackgroundBrush.TintColor = Args._Background ? FLinearColor::White : FLinearColor::Transparent;
	const FText Tip = Settings.Tips.IsEmpty() ? FText::GetEmpty()
		: Settings.Tips[FMath::RandRange(0, Settings.Tips.Num() - 1)];
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", Settings.FontSize);
	// Copy values now: the loading thread never calls back into the settings or game world.
	ChildSlot
	[
		SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(Settings.BackgroundColor).Padding(0)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SImage).Image(&BackgroundBrush)]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(48, 48, 48, 110)
			[SNew(STextBlock).Text(Tip).Font(Font).ColorAndOpacity(Settings.TextColor).WrapTextAt(1000)]
			+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(48)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 20, 0)
				[SNew(SThrobber).NumPieces(3)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[SNew(STextBlock).Text(Settings.LoadingText).Font(Font).ColorAndOpacity(Settings.TextColor)]
			]
		]
	];
}
