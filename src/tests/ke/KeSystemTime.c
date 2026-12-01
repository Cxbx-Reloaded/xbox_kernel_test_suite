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

TEST_FUNC(KeSystemTime)
{
    TEST_BEGIN();

    // KeSystemTime is an exported variable (KSYSTEM_TIME structure)
    // It contains the system time in 100ns units since Jan 1, 1601
    LONGLONG time1 = read_ksystem_time(&KeSystemTime);
    GEN_CHECK(time1 != 0, TRUE, "system time non-zero");

    // Matches KeQuerySystemTime (same 1 ms tick, allow one tick of skew)
    LARGE_INTEGER queried;
    KeQuerySystemTime(&queried);
    GEN_CHECK_RANGE(queried.QuadPart, time1, 20000, "KeQuerySystemTime matches KeSystemTime");

    // After a delay, it should advance (updated by the 1 ms clock interrupt)
    KeStallExecutionProcessor(5000); // 5ms
    LONGLONG time2 = read_ksystem_time(&KeSystemTime);
    GEN_CHECK(time2 > time1, TRUE, "time increases");
    GEN_CHECK(time2 - time1 >= 40000, TRUE, "5ms stall: elapsed >= 4ms");

    TEST_END();
}
