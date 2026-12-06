#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KfLowerIrql)
{
    TEST_BEGIN();

    // Values are recorded while raised and only checked (printed) after
    // returning to PASSIVE_LEVEL: printing writes the log file.

    // Raise to DISPATCH_LEVEL
    KIRQL old_irql = KfRaiseIrql(DISPATCH_LEVEL);
    KIRQL at_dispatch = KeGetCurrentIrql();

    // Lower to APC_LEVEL
    KfLowerIrql(APC_LEVEL);
    KIRQL at_apc = KeGetCurrentIrql();

    // Lower to the original level
    KfLowerIrql(old_irql);
    KIRQL restored = KeGetCurrentIrql();

    GEN_CHECK(old_irql, ==, PASSIVE_LEVEL, "original was PASSIVE_LEVEL");
    GEN_CHECK(at_dispatch, ==, DISPATCH_LEVEL, "at DISPATCH_LEVEL");
    GEN_CHECK(at_apc, ==, APC_LEVEL, "lowered to APC_LEVEL");
    GEN_CHECK(restored, ==, PASSIVE_LEVEL, "lowered to PASSIVE_LEVEL");

    TEST_END();
}
