#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KeRaiseIrqlToSynchLevel)
{
    TEST_BEGIN();

    // Should start at PASSIVE_LEVEL
    KIRQL current = KeGetCurrentIrql();
    GEN_CHECK(current, PASSIVE_LEVEL, "initial PASSIVE_LEVEL");

    // Recorded while raised, checked after lowering: printing writes the log
    // file, and SYNCH_LEVEL may mask the disk interrupt.
    KIRQL old_irql = KeRaiseIrqlToSynchLevel();
    KIRQL synch = KeGetCurrentIrql();
    KfLowerIrql(old_irql);
    current = KeGetCurrentIrql();

    GEN_CHECK(old_irql, PASSIVE_LEVEL, "old irql");
    GEN_CHECK((UCHAR)(synch >= DISPATCH_LEVEL), TRUE, "at or above DISPATCH_LEVEL");
    // needs hardware: exact SYNCH_LEVEL (nboxkrnl and Cxbx-Reloaded use 28 = CLOCK_LEVEL)
    GEN_INFO(synch, "SYNCH_LEVEL");
    GEN_CHECK(current, PASSIVE_LEVEL, "restored to PASSIVE_LEVEL");

    TEST_END();
}
