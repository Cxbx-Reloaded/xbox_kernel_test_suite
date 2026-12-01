#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

static volatile ULONG apc_executed = 0;

static VOID NTAPI apc_kernel_routine(
    PKAPC Apc,
    PKNORMAL_ROUTINE *NormalRoutine,
    PVOID *NormalContext,
    PVOID *SystemArgument1,
    PVOID *SystemArgument2)
{
    (void)NormalRoutine; (void)NormalContext;
    (void)SystemArgument1; (void)SystemArgument2;
    apc_executed = 1;
    // Free the APC since it's been delivered
    (void)Apc;
}

TEST_FUNC(KeInsertQueueApc)
{
    TEST_BEGIN();

    // Queuing an APC to the current thread is tricky - it may fire immediately
    // when IRQL drops. Test carefully.
    // Static: if a broken kernel leaves it queued, it must not point into a dead stack frame
    static KAPC apc;
    PKTHREAD thread = KeGetCurrentThread();

    apc_executed = 0;
    KeInitializeApc(&apc, thread, apc_kernel_routine, NULL, NULL, KernelMode, NULL);

    BOOLEAN inserted = KeInsertQueueApc(&apc, NULL, NULL, IO_NO_INCREMENT);
    GEN_CHECK(inserted, TRUE, "APC queued");

    // A kernel APC queued to the current thread at PASSIVE_LEVEL is delivered as
    // soon as KeInsertQueueApc lowers IRQL again, i.e. before it returns.
    GEN_CHECK(apc_executed, 1, "APC executed on return");
    // Give a late delivery a chance anyway
    LARGE_INTEGER delay;
    delay.QuadPart = -10000; // 1ms
    KeDelayExecutionThread(KernelMode, FALSE, &delay);

    GEN_CHECK(apc_executed, 1, "APC executed");
    GEN_CHECK(apc.Inserted, FALSE, "delivered APC no longer inserted");

    // --- An APC that is already queued cannot be inserted again ---
    // Raise to APC_LEVEL so the APC stays queued. Skipped if the first APC was
    // never delivered: re-initializing a still-queued KAPC would corrupt the APC list.
    if (apc_executed) {
        apc_executed = 0;
        KeInitializeApc(&apc, thread, apc_kernel_routine, NULL, NULL, KernelMode, NULL);
        KIRQL old_irql = KfRaiseIrql(APC_LEVEL);
        BOOLEAN inserted1 = KeInsertQueueApc(&apc, NULL, NULL, IO_NO_INCREMENT);
        BOOLEAN inserted2 = KeInsertQueueApc(&apc, NULL, NULL, IO_NO_INCREMENT);
        ULONG executed_at_apc_level = apc_executed;
        KfLowerIrql(old_irql); // delivers the APC
        GEN_CHECK(inserted1, TRUE, "insert at APC_LEVEL");
        GEN_CHECK(inserted2, FALSE, "second insert of queued APC fails");
        GEN_CHECK(executed_at_apc_level, 0, "not delivered at APC_LEVEL");
        GEN_CHECK(apc_executed, 1, "delivered after lowering to PASSIVE");
    }

    TEST_END();
}
