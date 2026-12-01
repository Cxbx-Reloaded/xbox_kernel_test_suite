#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KeRaiseIrqlToDpcLevel)
{
    TEST_BEGIN();

    // Values are recorded while raised and only checked (printed) after
    // returning to PASSIVE_LEVEL: printing writes the log file.

    // --- Start at PASSIVE_LEVEL ---
    KIRQL current = KeGetCurrentIrql();
    GEN_CHECK(current, PASSIVE_LEVEL, "initial PASSIVE_LEVEL");

    // --- Raise to DPC level, raise again while there, lower in two steps ---
    KIRQL old_irql = KeRaiseIrqlToDpcLevel();
    KIRQL at_dispatch = KeGetCurrentIrql();
    // Calling again while already at DPC: returns DISPATCH_LEVEL
    KIRQL old_irql2 = KeRaiseIrqlToDpcLevel();
    KIRQL still_dispatch = KeGetCurrentIrql();
    // Lower back (from the double-raise)
    KfLowerIrql(old_irql2);
    KIRQL after_inner = KeGetCurrentIrql();
    // Lower to original
    KfLowerIrql(old_irql);
    KIRQL restored = KeGetCurrentIrql();

    GEN_CHECK(old_irql, PASSIVE_LEVEL, "old irql was PASSIVE");
    GEN_CHECK(at_dispatch, DISPATCH_LEVEL, "now at DISPATCH_LEVEL");
    GEN_CHECK(old_irql2, DISPATCH_LEVEL, "already at DISPATCH");
    GEN_CHECK(still_dispatch, DISPATCH_LEVEL, "still DISPATCH_LEVEL");
    GEN_CHECK(after_inner, DISPATCH_LEVEL, "back to DISPATCH after inner lower");
    GEN_CHECK(restored, PASSIVE_LEVEL, "restored to PASSIVE_LEVEL");

    // --- Raise/lower cycle is repeatable ---
    BOOL cycle_ok = TRUE;
    for (ULONG i = 0; i < 5; i++) {
        KIRQL oi = KeRaiseIrqlToDpcLevel();
        KIRQL raised = KeGetCurrentIrql();
        KfLowerIrql(oi);
        if (oi != PASSIVE_LEVEL || raised != DISPATCH_LEVEL || KeGetCurrentIrql() != PASSIVE_LEVEL) {
            cycle_ok = FALSE;
        }
    }
    GEN_CHECK(cycle_ok, TRUE, "raise/lower cycles");

    TEST_END();
}
