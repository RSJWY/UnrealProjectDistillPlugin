#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SceneLoadingSettings.generated.h"

class UTexture2D;

/** Appearance of the blocking map-travel screen. Assets are resolved before travel. */
UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Scene Loading"))
class PROJECTDISTILLPLUGINS_API USceneLoadingSettings : public UDeveloperSettings
{
	GENERATED_BODY()
public:
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	UPROPERTY(Config, EditAnywhere, Category="Appearance")
	TSoftObjectPtr<UTexture2D> Background;

	UPROPERTY(Config, EditAnywhere, Category="Appearance")
	FLinearColor BackgroundColor = FLinearColor(0.015f, 0.025f, 0.05f);

	UPROPERTY(Config, EditAnywhere, Category="Appearance")
	FLinearColor TextColor = FLinearColor::White;

	UPROPERTY(Config, EditAnywhere, Category="Appearance", meta=(ClampMin="12", ClampMax="72"))
	int32 FontSize = 24;

	UPROPERTY(Config, EditAnywhere, Category="Appearance")
	FText LoadingText = NSLOCTEXT("SceneLoading", "Loading", "Loading...");

	UPROPERTY(Config, EditAnywhere, Category="Appearance")
	TArray<FText> Tips;

	UPROPERTY(Config, EditAnywhere, Category="Behavior", meta=(ClampMin="0", ClampMax="30", Units="s"))
	float MinimumDisplayTime = 1.0f;
};
