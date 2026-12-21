#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KfRaiseIrql)
{
    TEST_BEGIN();

    // NOTE: values are recorded while raised and only checked after returning to PASSIVE_LEVEL,
    // since printing writes the log file.

    KIRQL start = KeGetCurrentIrql();
    GEN_CHECK(start, ==, PASSIVE_LEVEL, "start");

    // Test 1: raising one level at a time from PASSIVE_LEVEL up to HIGH_LEVEL returns the previous
    // level and makes the new one current. Lowering one level at a time goes back down the same way.
    KIRQL raise_old[HIGH_LEVEL + 1];
    KIRQL raise_now[HIGH_LEVEL + 1];
    KIRQL lower_now[HIGH_LEVEL + 1];
    for (KIRQL irql = APC_LEVEL; irql <= HIGH_LEVEL; irql++) {
        raise_old[irql] = KfRaiseIrql(irql);
        raise_now[irql] = KeGetCurrentIrql();
    }
    for (KIRQL irql = HIGH_LEVEL; irql > PASSIVE_LEVEL; irql--) {
        KfLowerIrql(irql - 1);
        lower_now[irql - 1] = KeGetCurrentIrql();
    }
    ULONG bad_steps = 0;
    for (KIRQL irql = APC_LEVEL; irql <= HIGH_LEVEL; irql++) {
        if (raise_old[irql] != irql - 1 || raise_now[irql] != irql || lower_now[irql - 1] != irql - 1) {
            print("  step %u: raise returned %u, then current %u; lower to %u gave %u",
                  irql, raise_old[irql], raise_now[irql], irql - 1, lower_now[irql - 1]);
            bad_steps++;
        }
    }
    GEN_CHECK(bad_steps, ==, 0, "bad_steps");

    // Test 2: raising to the current level returns that level and changes nothing, at PASSIVE_LEVEL
    // and at DISPATCH_LEVEL.
    KIRQL same_passive_old = KfRaiseIrql(PASSIVE_LEVEL);
    KIRQL same_passive_now = KeGetCurrentIrql();
    KIRQL old_irql = KfRaiseIrql(DISPATCH_LEVEL);
    KIRQL same_dispatch_old = KfRaiseIrql(DISPATCH_LEVEL);
    KIRQL same_dispatch_now = KeGetCurrentIrql();
    KfLowerIrql(old_irql);
    GEN_CHECK(same_passive_old, ==, PASSIVE_LEVEL, "same_passive_old");
    GEN_CHECK(same_passive_now, ==, PASSIVE_LEVEL, "same_passive_now");
    GEN_CHECK(same_dispatch_old, ==, DISPATCH_LEVEL, "same_dispatch_old");
    GEN_CHECK(same_dispatch_now, ==, DISPATCH_LEVEL, "same_dispatch_now");

    // Test 3: a jump from PASSIVE_LEVEL straight to HIGH_LEVEL and back.
    KIRQL jump_old = KfRaiseIrql(HIGH_LEVEL);
    KIRQL jump_now = KeGetCurrentIrql();
    KfLowerIrql(jump_old);
    KIRQL jump_back = KeGetCurrentIrql();
    GEN_CHECK(jump_old, ==, PASSIVE_LEVEL, "jump_old");
    GEN_CHECK(jump_now, ==, HIGH_LEVEL, "jump_now");
    GEN_CHECK(jump_back, ==, PASSIVE_LEVEL, "jump_back");

    TEST_END();
}
