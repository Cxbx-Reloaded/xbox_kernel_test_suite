#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KeQueryInterruptTime)
{
    TEST_BEGIN();

    ULONGLONG time1 = KeQueryInterruptTime();
    GEN_CHECK(time1 != 0, TRUE, "interrupt time non-zero");

    // Should be monotonically increasing
    ULONGLONG time2 = KeQueryInterruptTime();
    GEN_CHECK(time2 >= time1, TRUE, "time2 >= time1");

    // After stall, should advance
    // Interrupt time only changes on the 1 ms clock interrupt; a 2 ms stall
    // crosses at least one tick (10000 units of 100ns).
    KeStallExecutionProcessor(2000); // 2ms
    ULONGLONG time3 = KeQueryInterruptTime();
    GEN_CHECK(time3 > time1, TRUE, "time3 > time1 after stall");
    GEN_CHECK(time3 - time1 >= 10000, TRUE, "2ms stall: elapsed >= 1ms");
    GEN_CHECK(time3 - time1 < 1000000, TRUE, "2ms stall: elapsed < 100ms");

    TEST_END();
}
