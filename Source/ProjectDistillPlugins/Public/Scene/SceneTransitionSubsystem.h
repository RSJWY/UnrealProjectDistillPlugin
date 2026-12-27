#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Engine/EngineBaseTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SceneTransitionSubsystem.generated.h"

struct FWorldContext;
class UTexture2D;
class UGameViewportClient;
class SWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSceneTransitionEvent, const FString&, MapPackage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSceneTransitionFailure, const FString&, MapPackage, const FString&, Reason);

/** Local, non-seamless OpenLevel travel. Does not implement multiplayer ServerTravel. */
UCLASS()
class PROJECTDISTILLPLUGINS_API USceneTransitionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Returns whether travel was accepted. Call on the game thread in a standalone game. */
	UFUNCTION(BlueprintCallable, Category="Scene Transition")
	bool OpenMap(TSoftObjectPtr<UWorld> Map);

	UFUNCTION(BlueprintPure, Category="Scene Transition")
	bool IsTransitioning() const { return bTransitioning; }

	UPROPERTY(BlueprintAssignable, Category="Scene Transition")
	FSceneTransitionEvent OnTransitionStarted;
	/** Map loaded; does not promise that custom gameplay initialization is complete. */
	UPROPERTY(BlueprintAssignable, Category="Scene Transition")
	FSceneTransitionEvent OnTransitionCompleted;
	/** Also fires for invalid requests; a rejected duplicate does not cancel the active travel. */
	UPROPERTY(BlueprintAssignable, Category="Scene Transition")
	FSceneTransitionFailure OnTransitionFailed;

private:
	void BeforeLoadMap(const FWorldContext& Context, const FString& MapName);
	void AfterLoadMap(UWorld* World);
	void TravelFailed(UWorld* World, ETravelFailure::Type Type, const FString& Error);
	void PrepareLoadingScreen();
	void FailActiveTravel(const FString& Reason);
	bool TickCompletion(float DeltaTime);
	void RemoveViewportLoadingScreen();

	bool bTransitioning = false;
	bool bOwnsLoadingScreen = false;
	bool bMapLoaded = false;
	bool bInsideOwnedLoad = false;
	bool bTravelQueued = false;
	uint64 QueuedFrame = 0;
	double PreviewStartedAt = 0;
	double PreviewDisplayUntil = 0;
	TSoftObjectPtr<UWorld> QueuedMap;
	TSharedPtr<SWidget> ViewportLoadingScreen;
	TWeakObjectPtr<UGameViewportClient> LoadingViewport;
	FString TargetPackage;
	FDelegateHandle PreLoadHandle;
	FDelegateHandle PostLoadHandle;
	FDelegateHandle FailureHandle;
	FTSTicker::FDelegateHandle CompletionTicker;

	// Keep the image alive while MoviePlayer owns its Slate brush. No UObject bindings in Slate.
	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> BackgroundTexture;
};
