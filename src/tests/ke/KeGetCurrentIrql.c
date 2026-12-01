#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KeGetCurrentIrql)
{
    TEST_BEGIN();

    // Values are recorded while raised and only checked (printed) after
    // returning to PASSIVE_LEVEL: printing writes the log file, which must not
    // happen at raised IRQL (at PROFILE_LEVEL the disk interrupt is masked).

    // --- At normal test execution: PASSIVE_LEVEL ---
    KIRQL irql = KeGetCurrentIrql();
    GEN_CHECK(irql, PASSIVE_LEVEL, "starts at PASSIVE_LEVEL");

    // --- After raise to DISPATCH_LEVEL ---
    KIRQL old = KfRaiseIrql(DISPATCH_LEVEL);
    KIRQL at_dispatch = KeGetCurrentIrql();
    KfLowerIrql(old);
    KIRQL after_lower = KeGetCurrentIrql();
    GEN_CHECK(at_dispatch, DISPATCH_LEVEL, "at DISPATCH_LEVEL");
    GEN_CHECK(after_lower, PASSIVE_LEVEL, "back to PASSIVE");

    // --- Raise to higher levels ---
    old = KfRaiseIrql(DISPATCH_LEVEL);
    KIRQL old2 = KfRaiseIrql(PROFILE_LEVEL);
    KIRQL at_profile = KeGetCurrentIrql();
    KfLowerIrql(old2);
    KIRQL back_dispatch = KeGetCurrentIrql();
    KfLowerIrql(old);
    KIRQL back_passive = KeGetCurrentIrql();
    GEN_CHECK(old2, DISPATCH_LEVEL, "old irql from DISPATCH");
    GEN_CHECK(at_profile, PROFILE_LEVEL, "at PROFILE_LEVEL");
    GEN_CHECK(back_dispatch, DISPATCH_LEVEL, "back to DISPATCH");
    GEN_CHECK(back_passive, PASSIVE_LEVEL, "back to PASSIVE after nested");

    // --- Consistency: multiple rapid calls ---
    for (ULONG i = 0; i < 10; i++) {
        GEN_CHECK(KeGetCurrentIrql(), PASSIVE_LEVEL, "consistent PASSIVE");
    }

    // --- APC_LEVEL ---
    old = KfRaiseIrql(APC_LEVEL);
    KIRQL at_apc = KeGetCurrentIrql();
    KfLowerIrql(old);
    GEN_CHECK(at_apc, APC_LEVEL, "at APC_LEVEL");
    GEN_CHECK(KeGetCurrentIrql(), PASSIVE_LEVEL, "restored to PASSIVE");

    TEST_END();
}
