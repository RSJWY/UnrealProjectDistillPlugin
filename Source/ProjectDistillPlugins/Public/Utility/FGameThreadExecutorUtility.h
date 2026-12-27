#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include <type_traits>

/** Dispatches to the game thread. Game-thread calls execute inline; worker calls return immediately.
 * Capture owned values or weak references. Referenced locals must outlive queued callbacks.
 */
class PROJECTDISTILLPLUGINS_API FGameThreadExecutorUtility
{
public:
    static void ExecuteOnGameThread(TFunction<void()> InCallback);

    /** Create the weak reference on the game thread before starting background work.
     * Checks context validity on the game thread just before execution.
     * Other captured objects still require their own lifetime management.
     */
    static void ExecuteOnGameThreadWithContext(
        TWeakObjectPtr<const UObject> InContextObject,
        TFunction<void()> InCallback);

    /** Game-thread callers only. Worker callers must use the weak-reference overload. */
    static void ExecuteOnGameThreadWithContext(
        const UObject* InContextObject,
        TFunction<void()> InCallback);

    /** Executes callbacks in order in one dispatch, skipping empty callbacks. */
    static void ExecuteBatchOnGameThread(TArray<TFunction<void()>> InCallbacks);

    /** Owns a copied or moved value until execution. Pointer targets remain caller-owned. */
    template <typename TData>
    static void ExecuteOnGameThreadWithData(
        TData InData,
        TFunction<void(const std::type_identity_t<TData>&)> InCallback)
    {
        if (!InCallback)
        {
            return;
        }

        ExecuteOnGameThread([Data = MoveTemp(InData), Callback = MoveTemp(InCallback)]()
        {
            Callback(Data);
        });
    }

    template <typename TData>
    static void ExecuteOnGameThreadWithDataAndContext(
        TWeakObjectPtr<const UObject> InContextObject,
        TData InData,
        TFunction<void(const std::type_identity_t<TData>&)> InCallback)
    {
        if (!InCallback)
        {
            return;
        }

        ExecuteOnGameThreadWithContext(InContextObject,
            [Data = MoveTemp(InData), Callback = MoveTemp(InCallback)]()
            {
                Callback(Data);
            });
    }

    /** Game-thread callers only. Worker callers must use the weak-reference overload. */
    template <typename TData>
    static void ExecuteOnGameThreadWithDataAndContext(
        const UObject* InContextObject,
        TData InData,
        TFunction<void(const std::type_identity_t<TData>&)> InCallback)
    {
        if (!ensureMsgf(IsInGameThread(),
            TEXT("Create a weak context on the game thread before dispatching from a worker.")))
        {
            return;
        }

        ExecuteOnGameThreadWithDataAndContext(
            TWeakObjectPtr<const UObject>(InContextObject), MoveTemp(InData), MoveTemp(InCallback));
    }
};
