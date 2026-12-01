#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KeTickCount)
{
    TEST_BEGIN();

    // KeTickCount is a kernel-exported variable: milliseconds since boot
    // (one increment per 1 ms clock interrupt). Non-zero after boot.
    volatile ULONG tick1 = KeTickCount;
    GEN_CHECK(tick1 != 0, TRUE, "tick count non-zero");

    // Stall for a bit and check it increases
    KeStallExecutionProcessor(20000); // 20ms = ~20 ticks of 1ms
    volatile ULONG tick2 = KeTickCount;
    GEN_CHECK(tick2 > tick1, TRUE, "tick2 > tick1");
    GEN_CHECK_RANGE(tick2 - tick1, 15, 85, "ticks in a 20ms stall");

    TEST_END();
}
