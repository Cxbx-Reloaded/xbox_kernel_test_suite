#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KfRaiseIrql)
{
    TEST_BEGIN();

    // Should start at PASSIVE_LEVEL
    KIRQL current = KeGetCurrentIrql();
    GEN_CHECK(current, ==, PASSIVE_LEVEL, "initial PASSIVE_LEVEL");

    // Values are recorded while raised and only checked (printed) after
    // returning to PASSIVE_LEVEL: printing writes the log file.

    // Raise from PASSIVE to APC_LEVEL
    KIRQL old_irql = KfRaiseIrql(APC_LEVEL);
    KIRQL at_apc = KeGetCurrentIrql();

    // Raise from APC to DISPATCH_LEVEL
    KIRQL old_irql2 = KfRaiseIrql(DISPATCH_LEVEL);
    KIRQL at_dispatch = KeGetCurrentIrql();

    // Restore back down
    KfLowerIrql(old_irql2);
    KIRQL lowered_apc = KeGetCurrentIrql();
    KfLowerIrql(old_irql);
    KIRQL lowered_passive = KeGetCurrentIrql();

    GEN_CHECK(old_irql, ==, PASSIVE_LEVEL, "old irql from PASSIVE");
    GEN_CHECK(at_apc, ==, APC_LEVEL, "raised to APC_LEVEL");
    GEN_CHECK(old_irql2, ==, APC_LEVEL, "old irql from APC");
    GEN_CHECK(at_dispatch, ==, DISPATCH_LEVEL, "raised to DISPATCH_LEVEL");
    GEN_CHECK(lowered_apc, ==, APC_LEVEL, "lowered to APC_LEVEL");
    GEN_CHECK(lowered_passive, ==, PASSIVE_LEVEL, "lowered to PASSIVE_LEVEL");

    TEST_END();
}
