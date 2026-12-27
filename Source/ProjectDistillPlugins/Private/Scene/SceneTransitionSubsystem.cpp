#include "Scene/SceneTransitionSubsystem.h"
#include "Scene/SceneLoadingSettings.h"
#include "Scene/SSceneLoadingScreen.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "MoviePlayer.h"
#include "UObject/UObjectGlobals.h"

void USceneTransitionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	CompletionTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &ThisClass::TickCompletion));
	PreLoadHandle = FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ThisClass::BeforeLoadMap);
	PostLoadHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::AfterLoadMap);
	if (GEngine)
	{
		FailureHandle = GEngine->OnTravelFailure().AddUObject(this, &ThisClass::TravelFailed);
	}
}

void USceneTransitionSubsystem::Deinitialize()
{
	RemoveViewportLoadingScreen();
	FTSTicker::GetCoreTicker().RemoveTicker(CompletionTicker);
	FCoreUObjectDelegates::PreLoadMapWithContext.Remove(PreLoadHandle);
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadHandle);
	if (GEngine) { GEngine->OnTravelFailure().Remove(FailureHandle); }
	if (bOwnsLoadingScreen && IsMoviePlayerEnabled())
	{
		GetMoviePlayer()->StopMovie();
		GetMoviePlayer()->WaitForMovieToFinish(false);
		GetMoviePlayer()->SetupLoadingScreen(FLoadingScreenAttributes());
	}
	Super::Deinitialize();
}

bool USceneTransitionSubsystem::OpenMap(TSoftObjectPtr<UWorld> Map)
{
	check(IsInGameThread());
	const FString Package = Map.ToSoftObjectPath().GetLongPackageName();
	auto Reject = [this, &Package](const FString& Reason)
	{
		OnTransitionFailed.Broadcast(Package, Reason);
		return false;
	};
	if (bTransitioning) { return Reject(TEXT("A map transition is already in progress.")); }
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld() || World->GetNetMode() != NM_Standalone)
	{
		return Reject(TEXT("OpenMap requires a standalone game world; use ServerTravel for multiplayer."));
	}
	if (!FPackageName::IsValidLongPackageName(Package) || !FPackageName::DoesPackageExist(Package))
	{
		return Reject(TEXT("Map package does not exist. Include the map in the cooked build."));
	}
	bTransitioning = true;
	TargetPackage = Package;
	PrepareLoadingScreen();
	if (ViewportLoadingScreen.IsValid())
	{
		// Give PIE a chance to paint the overlay before OpenLevel blocks its game thread.
		QueuedMap = Map;
		QueuedFrame = GFrameCounter;
		bTravelQueued = true;
	}
	else
	{
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, Map);
	}
	OnTransitionStarted.Broadcast(Package);
	return true;
}

void USceneTransitionSubsystem::PrepareLoadingScreen()
{
	UWorld* World = GetWorld();
	if (!World || IsRunningDedicatedServer() || ViewportLoadingScreen.IsValid() || bOwnsLoadingScreen) { return; }
	const bool bPIE = World->WorldType == EWorldType::PIE;
	if (!bPIE && !IsMoviePlayerEnabled()) { return; }
	const USceneLoadingSettings* Settings = GetDefault<USceneLoadingSettings>();
	BackgroundTexture = Settings->Background.LoadSynchronous();
	TSharedRef<SWidget> Widget = SNew(SSceneLoadingScreen).Settings(Settings).Background(BackgroundTexture);
	if (bPIE)
	{
		// Each PIE instance owns its viewport; never use the global MoviePlayer here.
		if (UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient())
		{
			LoadingViewport = Viewport;
			ViewportLoadingScreen = Widget;
			PreviewStartedAt = FPlatformTime::Seconds();
			PreviewDisplayUntil = PreviewStartedAt + FMath::Max(0.0f, Settings->MinimumDisplayTime);
			Viewport->AddViewportWidgetContent(Widget, MAX_int32);
		}
		return;
	}
	FLoadingScreenAttributes Screen;
	Screen.MinimumLoadingScreenDisplayTime = Settings->MinimumDisplayTime;
	Screen.bAutoCompleteWhenLoadingCompletes = true;
	Screen.bMoviesAreSkippable = false;
	Screen.WidgetLoadingScreen = Widget;
	GetMoviePlayer()->SetupLoadingScreen(Screen);
	bOwnsLoadingScreen = true;
}

void USceneTransitionSubsystem::BeforeLoadMap(const FWorldContext& Context, const FString& MapName)
{
	// Global delegates also fire for other worlds/PIE instances. Only handle our own request.
	if (bTransitioning && Context.OwningGameInstance == GetGameInstance())
	{
		bInsideOwnedLoad = true;
		if (!bOwnsLoadingScreen) { PrepareLoadingScreen(); }
	}
}

void USceneTransitionSubsystem::AfterLoadMap(UWorld* World)
{
	// LoadMap is synchronous: its matching null notification belongs to our active scoped load.
	if (!World && bInsideOwnedLoad)
	{
		FailActiveTravel(TEXT("The engine failed to load the target map."));
		return;
	}
	if (!bTransitioning || !World || World->GetGameInstance() != GetGameInstance()) { return; }
	bInsideOwnedLoad = false;
	if (UWorld::RemovePIEPrefix(World->GetPackage()->GetName()) != TargetPackage)
	{
		FailActiveTravel(TEXT("Travel completed in an unexpected map."));
		return;
	}
	// MoviePlayer auto-completes after LoadMap, preserving MinimumDisplayTime.
	// Dispatch completion on a later tick, after MoviePlayer has released its old widget.
	bMapLoaded = true;
}

bool USceneTransitionSubsystem::TickCompletion(float DeltaTime)
{
	if (bTravelQueued && GFrameCounter >= QueuedFrame + 2 && FPlatformTime::Seconds() >= PreviewStartedAt + 0.1)
	{
		bTravelQueued = false;
		const TSoftObjectPtr<UWorld> Map = QueuedMap;
		QueuedMap.Reset();
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, Map);
	}
	const bool bPreviewFinished = !ViewportLoadingScreen.IsValid() || FPlatformTime::Seconds() >= PreviewDisplayUntil;
	if (bTransitioning && bMapLoaded && bPreviewFinished && (!bOwnsLoadingScreen || !GetMoviePlayer()->IsMovieCurrentlyPlaying()))
	{
		const FString CompletedPackage = TargetPackage;
		bTransitioning = false;
		bMapLoaded = false;
		bOwnsLoadingScreen = false;
		TargetPackage.Reset();
		RemoveViewportLoadingScreen();
		BackgroundTexture = nullptr;
		OnTransitionCompleted.Broadcast(CompletedPackage);
	}
	return true;
}

void USceneTransitionSubsystem::RemoveViewportLoadingScreen()
{
	if (ViewportLoadingScreen.IsValid() && LoadingViewport.IsValid())
	{
		LoadingViewport->RemoveViewportWidgetContent(ViewportLoadingScreen.ToSharedRef());
	}
	ViewportLoadingScreen.Reset();
	LoadingViewport.Reset();
	bTravelQueued = false;
	QueuedMap.Reset();
}

void USceneTransitionSubsystem::TravelFailed(UWorld* World, ETravelFailure::Type Type, const FString& Error)
{
	if (bTransitioning && World && World->GetGameInstance() == GetGameInstance())
	{
		FailActiveTravel(Error);
	}
}

void USceneTransitionSubsystem::FailActiveTravel(const FString& Reason)
{
	RemoveViewportLoadingScreen();
	const FString FailedPackage = TargetPackage;
	bTransitioning = false;
	bMapLoaded = false;
	bInsideOwnedLoad = false;
	TargetPackage.Reset();
	if (bOwnsLoadingScreen && IsMoviePlayerEnabled())
	{
		GetMoviePlayer()->StopMovie();
		// Join the loading thread before clearing attributes/brushes it may still use.
		GetMoviePlayer()->WaitForMovieToFinish(false);
		GetMoviePlayer()->SetupLoadingScreen(FLoadingScreenAttributes());
	}
	bOwnsLoadingScreen = false;
	OnTransitionFailed.Broadcast(FailedPackage, Reason);
}
