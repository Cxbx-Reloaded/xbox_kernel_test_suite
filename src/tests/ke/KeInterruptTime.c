#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

// Read a KSYSTEM_TIME the way NT readers do: the clock interrupt writes
// High2Time, LowPart, High1Time in that order, so retry until High1 == High2.
static LONGLONG read_ksystem_time(volatile KSYSTEM_TIME* t)
{
    LARGE_INTEGER v;
    do {
        v.HighPart = t->High1Time;
        v.LowPart = t->LowPart;
    } while (v.HighPart != t->High2Time);
    return v.QuadPart;
}

TEST_FUNC(KeInterruptTime)
{
    TEST_BEGIN();

    // KeInterruptTime is an exported variable (KSYSTEM_TIME structure)
    // It contains the interrupt time in 100ns units
    LONGLONG time1 = read_ksystem_time(&KeInterruptTime);
    GEN_CHECK(time1 != 0, TRUE, "interrupt time non-zero");

    // Matches KeQueryInterruptTime (allow one tick of skew)
    ULONGLONG queried = KeQueryInterruptTime();
    GEN_CHECK_RANGE((LONGLONG)queried, time1, 20000, "KeQueryInterruptTime matches KeInterruptTime");

    // After a delay, it should advance (updated by the 1 ms clock interrupt)
    KeStallExecutionProcessor(5000); // 5ms
    LONGLONG time2 = read_ksystem_time(&KeInterruptTime);
    GEN_CHECK(time2 > time1, TRUE, "time increases");
    GEN_CHECK(time2 - time1 >= 40000, TRUE, "5ms stall: elapsed >= 4ms");

    TEST_END();
}
