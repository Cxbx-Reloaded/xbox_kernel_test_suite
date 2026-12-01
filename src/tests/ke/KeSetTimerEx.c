#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KeSetTimerEx)
{
    TEST_BEGIN();

    KTIMER timer;
    KeInitializeTimerEx(&timer, NotificationTimer);
    // Bounded wait so a timer that never fires fails the check instead of hanging the suite
    LARGE_INTEGER max_wait;
    max_wait.QuadPart = -20000000LL; // 2 seconds

    // Set timer with no period (one-shot)
    LARGE_INTEGER due_time;
    due_time.QuadPart = -10000; // 1ms

    BOOLEAN was_set = KeSetTimerEx(&timer, due_time, 0, NULL);
    GEN_CHECK(was_set, FALSE, "not previously set");

    NTSTATUS status = KeWaitForSingleObject(&timer, Executive, KernelMode, FALSE, &max_wait);
    GEN_CHECK(status, STATUS_SUCCESS, "one-shot timer fired");
    GEN_CHECK(timer.Header.Inserted, FALSE, "one-shot timer left the timer queue");

    // --- Periodic synchronization timer: fires repeatedly, stays queued ---
    KTIMER periodic;
    KeInitializeTimerEx(&periodic, SynchronizationTimer);
    was_set = KeSetTimerEx(&periodic, due_time, 2, NULL); // period 2 ms
    GEN_CHECK(was_set, FALSE, "periodic not previously set");
    for (int i = 0; i < 3; i++) {
        status = KeWaitForSingleObject(&periodic, Executive, KernelMode, FALSE, &max_wait);
        GEN_CHECK(status, STATUS_SUCCESS, "periodic timer fired");
    }
    GEN_CHECK(periodic.Period, 2, "period stored");
    // A periodic timer is re-inserted after each expiration, so cancel finds it queued
    BOOLEAN was_inserted = KeCancelTimer(&periodic);
    GEN_CHECK(was_inserted, TRUE, "periodic timer still queued");

    // The timers live on this stack frame: never leave them in the timer queue.
    KeCancelTimer(&timer);
    KeCancelTimer(&periodic);

    TEST_END();
}
