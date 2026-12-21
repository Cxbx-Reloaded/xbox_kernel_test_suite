#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

// Static: a DPC or APC still queued after a failed test must not point into a dead stack frame.
static KDPC dpc;
static KAPC apc;
static volatile ULONG delivery_count;
static volatile ULONG dpc_order;
static volatile ULONG apc_order;
static volatile KIRQL dpc_irql;
static volatile KIRQL apc_irql;

static VOID NTAPI dpc_routine(PKDPC Dpc, PVOID DeferredContext, PVOID SystemArgument1, PVOID SystemArgument2)
{
    (void)Dpc; (void)DeferredContext; (void)SystemArgument1; (void)SystemArgument2;
    dpc_irql = KeGetCurrentIrql();
    dpc_order = ++delivery_count;
}

static VOID NTAPI apc_routine(PKAPC Apc, PKNORMAL_ROUTINE* NormalRoutine, PVOID* NormalContext,
                              PVOID* SystemArgument1, PVOID* SystemArgument2)
{
    (void)Apc; (void)NormalRoutine; (void)NormalContext; (void)SystemArgument1; (void)SystemArgument2;
    apc_irql = KeGetCurrentIrql();
    apc_order = ++delivery_count;
}

// Raises to DISPATCH_LEVEL and queues a DPC and a kernel APC to the current thread, neither of
// which can be delivered at that level.
static KIRQL queue_dpc_and_apc(BOOLEAN* dpc_inserted, BOOLEAN* apc_inserted)
{
    delivery_count = dpc_order = apc_order = 0;
    dpc_irql = apc_irql = 0xFF;
    KeInitializeDpc(&dpc, dpc_routine, NULL);
    KeInitializeApc(&apc, KeGetCurrentThread(), apc_routine, NULL, NULL, KernelMode, NULL);
    KIRQL old_irql = KfRaiseIrql(DISPATCH_LEVEL);
    *dpc_inserted = KeInsertQueueDpc(&dpc, NULL, NULL);
    *apc_inserted = KeInsertQueueApc(&apc, NULL, NULL, IO_NO_INCREMENT);
    return old_irql;
}

TEST_FUNC(KfLowerIrql)
{
    TEST_BEGIN();

    // NOTE: values are recorded while raised and only checked after returning to PASSIVE_LEVEL,
    // since printing writes the log file.

    BOOLEAN dpc_inserted, apc_inserted;

    // Test 1: lowering one level at a time from DISPATCH_LEVEL. Lowering to the current level
    // delivers nothing. The DPC runs at DISPATCH_LEVEL once the level drops below it, and the
    // kernel APC runs at APC_LEVEL once the level drops to PASSIVE_LEVEL.
    KIRQL old_irql = queue_dpc_and_apc(&dpc_inserted, &apc_inserted);
    KfLowerIrql(DISPATCH_LEVEL);
    ULONG count_at_dispatch = delivery_count;
    KIRQL irql_at_dispatch = KeGetCurrentIrql();
    KfLowerIrql(APC_LEVEL);
    ULONG dpc_order_at_apc = dpc_order;
    ULONG apc_order_at_apc = apc_order;
    KIRQL irql_at_apc = KeGetCurrentIrql();
    KfLowerIrql(old_irql);
    KIRQL irql_at_passive = KeGetCurrentIrql();
    GEN_CHECK(old_irql, ==, PASSIVE_LEVEL, "1:old_irql");
    GEN_CHECK(dpc_inserted, ==, TRUE, "1:dpc_inserted");
    GEN_CHECK(apc_inserted, ==, TRUE, "1:apc_inserted");
    GEN_CHECK(count_at_dispatch, ==, 0, "1:delivered_at_dispatch");
    GEN_CHECK(irql_at_dispatch, ==, DISPATCH_LEVEL, "1:irql_at_dispatch");
    GEN_CHECK(dpc_order_at_apc, ==, 1, "1:dpc_order_at_apc");
    GEN_CHECK(apc_order_at_apc, ==, 0, "1:apc_order_at_apc");
    GEN_CHECK(irql_at_apc, ==, APC_LEVEL, "1:irql_at_apc");
    GEN_CHECK(apc_order, ==, 2, "1:apc_order_at_passive");
    GEN_CHECK(irql_at_passive, ==, PASSIVE_LEVEL, "1:irql_at_passive");
    GEN_CHECK(dpc_irql, ==, DISPATCH_LEVEL, "1:dpc_irql");
    GEN_CHECK(apc_irql, ==, APC_LEVEL, "1:apc_irql");

    // Test 2: lowering straight from HIGH_LEVEL to PASSIVE_LEVEL delivers both, the DPC first.
    old_irql = queue_dpc_and_apc(&dpc_inserted, &apc_inserted);
    KfRaiseIrql(HIGH_LEVEL);
    KfLowerIrql(old_irql);
    KIRQL irql_after_jump = KeGetCurrentIrql();
    GEN_CHECK(dpc_inserted, ==, TRUE, "2:dpc_inserted");
    GEN_CHECK(apc_inserted, ==, TRUE, "2:apc_inserted");
    GEN_CHECK(dpc_order, ==, 1, "2:dpc_order");
    GEN_CHECK(apc_order, ==, 2, "2:apc_order");
    GEN_CHECK(irql_after_jump, ==, PASSIVE_LEVEL, "2:irql_after_jump");
    GEN_CHECK(dpc_irql, ==, DISPATCH_LEVEL, "2:dpc_irql");
    GEN_CHECK(apc_irql, ==, APC_LEVEL, "2:apc_irql");

    TEST_END();
}
