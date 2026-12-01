#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(NtSetSystemTime)
{
    TEST_BEGIN();

    // Get current time first. KeQueryInterruptTime is not affected by NtSetSystemTime, so it
    // measures the time spent in this test, to restore the clock without losing that time.
    LARGE_INTEGER current_time;
    KeQuerySystemTime(&current_time);
    ULONGLONG start_interrupt_time = KeQueryInterruptTime();
    GEN_CHECK(current_time.QuadPart > 0, TRUE, "current time valid");

    // Set time to current + 1 second, capture previous
    LARGE_INTEGER new_time;
    new_time.QuadPart = current_time.QuadPart + 10000000LL; // +1 second

    LARGE_INTEGER previous_time;
    previous_time.QuadPart = 0;
    NTSTATUS status = NtSetSystemTime(&new_time, &previous_time);
    GEN_CHECK(status, STATUS_SUCCESS, "set time +1s");
    GEN_CHECK(previous_time.QuadPart >= current_time.QuadPart, TRUE, "previous time not before start");
    GEN_CHECK(previous_time.QuadPart < new_time.QuadPart, TRUE, "previous time is the old time");

    // Verify time moved forward
    LARGE_INTEGER after_set;
    KeQuerySystemTime(&after_set);
    GEN_CHECK(after_set.QuadPart >= new_time.QuadPart, TRUE, "time advanced");

    // Restore the original time plus the elapsed time; this also covers a NULL PreviousTime
    LARGE_INTEGER restore_time;
    restore_time.QuadPart = current_time.QuadPart + (LONGLONG)(KeQueryInterruptTime() - start_interrupt_time);
    status = NtSetSystemTime(&restore_time, NULL);
    GEN_CHECK(status, STATUS_SUCCESS, "restore time (NULL prev)");

    TEST_END();
}
