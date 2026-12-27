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

// In raise_to: the test does not call KfRaiseIrql. In dpc_irql and apc_irql: the routine did not run.
#define IRQL_NONE (KIRQL)-1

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

typedef struct {
    KIRQL expect_entry_irql;      // IRQL the previous test left behind
    KIRQL raise_to;               // IRQL_NONE: no KfRaiseIrql call
    KIRQL lower_to;
    ULONG expect_before_lower;    // routines that ran before KfLowerIrql (while queueing)
    ULONG expect_dpc_order;       // 0: the DPC did not run
    ULONG expect_apc_order;       // 0: the APC did not run
    KIRQL expect_irql;            // IRQL right after KfLowerIrql
    // Filled in by the test.
    KIRQL entry_irql;
    ULONG before_lower;
    ULONG dpc_order;
    ULONG apc_order;
    KIRQL dpc_irql;
    KIRQL apc_irql;
    KIRQL irql;
} lower_test_t;

// Each test queues the DPC and the APC (a no-op while still queued), then lowers. Tests run in
// order: the ones without a raise start from the IRQL the previous test left behind, which
// expect_entry_irql makes explicit. Below DISPATCH_LEVEL a queued DPC runs at once, inside
// KeInsertQueueDpc, so expect_before_lower counts it there instead of at the lower.
static lower_test_t lower_tests[] = {
    // Test #1: raise to HIGH_LEVEL, lower to PASSIVE_LEVEL. Both are delivered, the DPC first.
    { .expect_entry_irql = PASSIVE_LEVEL,  .raise_to = HIGH_LEVEL,     .lower_to = PASSIVE_LEVEL,
      .expect_before_lower = 0, .expect_dpc_order = 1, .expect_apc_order = 2, .expect_irql = PASSIVE_LEVEL },
    // Test #2: raise to DISPATCH_LEVEL, lower to PASSIVE_LEVEL. Same as test #1.
    { .expect_entry_irql = PASSIVE_LEVEL,  .raise_to = DISPATCH_LEVEL, .lower_to = PASSIVE_LEVEL,
      .expect_before_lower = 0, .expect_dpc_order = 1, .expect_apc_order = 2, .expect_irql = PASSIVE_LEVEL },
    // Test #3: raise to APC_LEVEL, lower to PASSIVE_LEVEL. The DPC already runs while queued.
    { .expect_entry_irql = PASSIVE_LEVEL,  .raise_to = APC_LEVEL,      .lower_to = PASSIVE_LEVEL,
      .expect_before_lower = 1, .expect_dpc_order = 1, .expect_apc_order = 2, .expect_irql = PASSIVE_LEVEL },
    // Test #4: raise to DISPATCH_LEVEL, lower to DISPATCH_LEVEL. Nothing is delivered.
    { .expect_entry_irql = PASSIVE_LEVEL,  .raise_to = DISPATCH_LEVEL, .lower_to = DISPATCH_LEVEL,
      .expect_before_lower = 0, .expect_dpc_order = 0, .expect_apc_order = 0, .expect_irql = DISPATCH_LEVEL },
    // Test #5: no raise, lower to DISPATCH_LEVEL again. Still nothing is delivered.
    { .expect_entry_irql = DISPATCH_LEVEL, .raise_to = IRQL_NONE,      .lower_to = DISPATCH_LEVEL,
      .expect_before_lower = 0, .expect_dpc_order = 0, .expect_apc_order = 0, .expect_irql = DISPATCH_LEVEL },
    // Test #6: no raise, lower to APC_LEVEL. Only the DPC is delivered; the APC stays queued.
    { .expect_entry_irql = DISPATCH_LEVEL, .raise_to = IRQL_NONE,      .lower_to = APC_LEVEL,
      .expect_before_lower = 0, .expect_dpc_order = 1, .expect_apc_order = 0, .expect_irql = APC_LEVEL },
    // Test #7: raise to APC_LEVEL, lower to APC_LEVEL. The APC stays queued.
    { .expect_entry_irql = APC_LEVEL,      .raise_to = APC_LEVEL,      .lower_to = APC_LEVEL,
      .expect_before_lower = 1, .expect_dpc_order = 1, .expect_apc_order = 0, .expect_irql = APC_LEVEL },
    // Test #8: no raise, lower to APC_LEVEL again. The APC still stays queued.
    { .expect_entry_irql = APC_LEVEL,      .raise_to = IRQL_NONE,      .lower_to = APC_LEVEL,
      .expect_before_lower = 1, .expect_dpc_order = 1, .expect_apc_order = 0, .expect_irql = APC_LEVEL },
    // Test #9: no raise, lower to PASSIVE_LEVEL. The APC queued since test #4 is delivered.
    { .expect_entry_irql = APC_LEVEL,      .raise_to = IRQL_NONE,      .lower_to = PASSIVE_LEVEL,
      .expect_before_lower = 1, .expect_dpc_order = 1, .expect_apc_order = 2, .expect_irql = PASSIVE_LEVEL },
};

TEST_FUNC(KfLowerIrql)
{
    TEST_BEGIN();

    // NOTE: results are recorded while raised and only checked back at PASSIVE_LEVEL,
    // since printing writes the log file.

    KeInitializeDpc(&dpc, dpc_routine, NULL);
    KeInitializeApc(&apc, KeGetCurrentThread(), apc_routine, NULL, NULL, KernelMode, NULL);

    const ULONG count = sizeof(lower_tests) / sizeof(lower_tests[0]);

    for (ULONG i = 0; i < count; i++) {
        lower_test_t* t = &lower_tests[i];

        delivery_count = dpc_order = apc_order = 0;
        dpc_irql = apc_irql = IRQL_NONE;
        t->entry_irql = KeGetCurrentIrql();
        if (t->raise_to != IRQL_NONE) {
            KfRaiseIrql(t->raise_to);
        }
        KeInsertQueueDpc(&dpc, NULL, NULL);
        KeInsertQueueApc(&apc, NULL, NULL, IO_NO_INCREMENT);
        t->before_lower = delivery_count;

        KfLowerIrql(t->lower_to);
        t->dpc_order = dpc_order;
        t->apc_order = apc_order;
        t->dpc_irql = dpc_irql;
        t->apc_irql = apc_irql;
        t->irql = KeGetCurrentIrql();
    }

    for (ULONG i = 0; i < count; i++) {
        lower_test_t* t = &lower_tests[i];
        GEN_CHECK_ARRAY_MEMBER_INDEX(lower_tests, entry_irql, ==, expect_entry_irql, "lower_tests", i);
        GEN_CHECK_ARRAY_MEMBER_INDEX(lower_tests, before_lower, ==, expect_before_lower, "lower_tests", i);
        GEN_CHECK_ARRAY_MEMBER_INDEX(lower_tests, dpc_order, ==, expect_dpc_order, "lower_tests", i);
        GEN_CHECK_ARRAY_MEMBER_INDEX(lower_tests, apc_order, ==, expect_apc_order, "lower_tests", i);
        KIRQL expect_dpc_irql = t->expect_dpc_order ? DISPATCH_LEVEL : IRQL_NONE;
        KIRQL expect_apc_irql = t->expect_apc_order ? APC_LEVEL : IRQL_NONE;
        GEN_CHECK_ARRAY_MEMBER_DIRECT(t->dpc_irql, ==, expect_dpc_irql, "lower_tests", i, "dpc_irql");
        GEN_CHECK_ARRAY_MEMBER_DIRECT(t->apc_irql, ==, expect_apc_irql, "lower_tests", i, "apc_irql");
        GEN_CHECK_ARRAY_MEMBER_INDEX(lower_tests, irql, ==, expect_irql, "lower_tests", i);
    }

    TEST_END();
}
