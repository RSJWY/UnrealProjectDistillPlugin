#include "Utility/FGameThreadExecutorUtility.h"

#include "Async/Async.h"

void FGameThreadExecutorUtility::ExecuteOnGameThread(TFunction<void()> InCallback)
{
    if (!InCallback)
    {
        return;
    }

    if (IsInGameThread())
    {
        InCallback();
        return;
    }

    AsyncTask(ENamedThreads::GameThread, MoveTemp(InCallback));
}

void FGameThreadExecutorUtility::ExecuteOnGameThreadWithContext(
    TWeakObjectPtr<const UObject> InContextObject,
    TFunction<void()> InCallback)
{
    if (!InCallback)
    {
        return;
    }

    ExecuteOnGameThread([Context = InContextObject, Callback = MoveTemp(InCallback)]()
    {
        if (Context.IsValid())
        {
            Callback();
        }
    });
}

void FGameThreadExecutorUtility::ExecuteOnGameThreadWithContext(
    const UObject* InContextObject,
    TFunction<void()> InCallback)
{
    if (!ensureMsgf(IsInGameThread(),
        TEXT("Create a weak context on the game thread before dispatching from a worker.")))
    {
        return;
    }

    ExecuteOnGameThreadWithContext(
        TWeakObjectPtr<const UObject>(InContextObject), MoveTemp(InCallback));
}

void FGameThreadExecutorUtility::ExecuteBatchOnGameThread(TArray<TFunction<void()>> InCallbacks)
{
    if (InCallbacks.IsEmpty())
    {
        return;
    }

    ExecuteOnGameThread([Callbacks = MoveTemp(InCallbacks)]()
    {
        for (const TFunction<void()>& Callback : Callbacks)
        {
            if (Callback)
            {
                Callback();
            }
        }
    });
}
