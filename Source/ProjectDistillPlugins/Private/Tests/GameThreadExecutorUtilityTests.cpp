#include "Utility/FGameThreadExecutorUtility.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Async/Async.h"
#include "Components/SceneComponent.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"

namespace GameThreadExecutorTests
{
    struct FDispatchState
    {
        int32 Remaining = 3;
        bool bOnGameThread = true;
        FString Data;
        int32 BatchOrder = 0;
    };

    class FWaitForDispatch final : public IAutomationLatentCommand
    {
    public:
        FWaitForDispatch(FAutomationTestBase* InTest, TSharedRef<FDispatchState, ESPMode::ThreadSafe> InState)
            : Test(InTest), State(InState), Deadline(FPlatformTime::Seconds() + 10.0)
        {
        }

        virtual bool Update() override
        {
            if (State->Remaining > 0)
            {
                if (FPlatformTime::Seconds() < Deadline)
                {
                    return false;
                }
                Test->AddError(TEXT("Timed out waiting for game-thread callbacks."));
                return true;
            }

            Test->TestTrue(TEXT("Worker callbacks execute on the game thread"), State->bOnGameThread);
            Test->TestEqual(TEXT("Moved data survives worker completion"), State->Data, FString(TEXT("payload")));
            Test->TestEqual(TEXT("Batch preserves order and skips empty callbacks"), State->BatchOrder, 12);
            return true;
        }

    private:
        FAutomationTestBase* Test;
        TSharedRef<FDispatchState, ESPMode::ThreadSafe> State;
        double Deadline;
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameThreadExecutorTest,
    "ProjectDistill.Utilities.GameThreadExecutor",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGameThreadExecutorTest::RunTest(const FString& Parameters)
{
    using namespace GameThreadExecutorTests;
    bool bRanInline = false;
    FGameThreadExecutorUtility::ExecuteOnGameThread([&bRanInline]() { bRanInline = true; });
    TestTrue(TEXT("Game-thread dispatch executes inline"), bRanInline);
    FGameThreadExecutorUtility::ExecuteOnGameThread({});
    FGameThreadExecutorUtility::ExecuteBatchOnGameThread({});

    UObject* Context = NewObject<USceneComponent>();
    int32 Value = 0;
    FGameThreadExecutorUtility::ExecuteOnGameThreadWithDataAndContext(
        Context, 42, [&Value](const int32& Data) { Value = Data; });
    TestEqual(TEXT("Raw-context template accepts a lambda and executes inline"), Value, 42);

    TWeakObjectPtr<const UObject> ExpiredContext(Context);
    Context->MarkAsGarbage();
    FGameThreadExecutorUtility::ExecuteOnGameThreadWithContext(
        ExpiredContext, [&Value]() { Value = -1; });
    FGameThreadExecutorUtility::ExecuteOnGameThreadWithDataAndContext(
        ExpiredContext, 99, [&Value](const int32& Data) { Value = Data; });
    TestEqual(TEXT("Destroyed context skips callbacks"), Value, 42);

    const TWeakObjectPtr<const UObject> WeakContext(GetTransientPackage());
    const auto State = MakeShared<FDispatchState, ESPMode::ThreadSafe>();
    Async(EAsyncExecution::ThreadPool, [State, WeakContext]()
    {
        FGameThreadExecutorUtility::ExecuteOnGameThreadWithData(
            FString(TEXT("payload")), [State](const FString& Data)
            {
                State->bOnGameThread &= IsInGameThread();
                State->Data = Data;
                --State->Remaining;
            });
        FGameThreadExecutorUtility::ExecuteOnGameThreadWithContext(WeakContext, [State]()
        {
            State->bOnGameThread &= IsInGameThread();
            --State->Remaining;
        });
        TArray<TFunction<void()>> Batch;
        Batch.Add([State]()
        {
            State->bOnGameThread &= IsInGameThread();
            State->BatchOrder = 1;
        });
        Batch.Add(TFunction<void()>());
        Batch.Add([State]()
        {
            State->BatchOrder = State->BatchOrder * 10 + 2;
            --State->Remaining;
        });
        FGameThreadExecutorUtility::ExecuteBatchOnGameThread(MoveTemp(Batch));
    });
    ADD_LATENT_AUTOMATION_COMMAND(FWaitForDispatch(this, State));
    return true;
}

#endif
