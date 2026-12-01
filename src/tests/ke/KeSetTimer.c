#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KeSetTimer)
{
    TEST_BEGIN();

    KTIMER timer;
    KTIMER sync_timer;
    LARGE_INTEGER due_time;
    // Bounded wait so a timer that never fires fails the check instead of hanging the suite
    LARGE_INTEGER max_wait;
    max_wait.QuadPart = -20000000LL; // 2 seconds

    // --- Set and wait for a short timer ---
    KeInitializeTimerEx(&timer, NotificationTimer);
    KeInitializeTimerEx(&sync_timer, SynchronizationTimer);
    due_time.QuadPart = -10000; // 1ms relative

    BOOLEAN was_set = KeSetTimer(&timer, due_time, NULL);
    GEN_CHECK(was_set, FALSE, "timer was not previously set");
    GEN_CHECK(timer.Header.Inserted, TRUE, "timer inserted");

    NTSTATUS status = KeWaitForSingleObject(&timer, Executive, KernelMode, FALSE, &max_wait);
    GEN_CHECK(status, STATUS_SUCCESS, "timer fired");
    GEN_CHECK(timer.Header.SignalState, 1, "timer signaled after fire");
    GEN_CHECK(timer.Header.Inserted, FALSE, "fired timer removed from timer queue");

    // --- Set an already-signaled (fired) timer (re-arm) ---
    // KeSetTimer returns whether the timer was still in the timer queue (NT
    // semantics), not whether it was signaled: a fired timer is no longer queued.
    due_time.QuadPart = -10000;
    was_set = KeSetTimer(&timer, due_time, NULL);
    GEN_CHECK(was_set, FALSE, "fired timer was not in timer queue");
    // Timer should be re-armed (not signaled until fires)
    GEN_CHECK(timer.Header.SignalState, 0, "re-armed timer not signaled");

    status = KeWaitForSingleObject(&timer, Executive, KernelMode, FALSE, &max_wait);
    GEN_CHECK(status, STATUS_SUCCESS, "re-armed timer fired");

    // --- Re-set a pending timer: returns TRUE ---
    due_time.QuadPart = -10000000; // 1 second (won't fire in time)
    KeSetTimer(&timer, due_time, NULL);
    was_set = KeSetTimer(&timer, due_time, NULL);
    GEN_CHECK(was_set, TRUE, "pending timer was in timer queue");

    // --- Cancel before fire ---
    KeInitializeTimerEx(&timer, NotificationTimer);
    KeSetTimer(&timer, due_time, NULL);
    BOOLEAN was_inserted = KeCancelTimer(&timer);
    GEN_CHECK(was_inserted, TRUE, "cancel returns TRUE (was pending)");
    GEN_CHECK(timer.Header.SignalState, 0, "cancelled timer not signaled");

    // Poll: should timeout since timer was cancelled
    LARGE_INTEGER zero_timeout;
    zero_timeout.QuadPart = 0;
    status = KeWaitForSingleObject(&timer, Executive, KernelMode, FALSE, &zero_timeout);
    GEN_CHECK(status, STATUS_TIMEOUT, "cancelled timer not satisfied");

    // --- Synchronization timer auto-resets on wait ---
    due_time.QuadPart = -10000;
    KeSetTimer(&sync_timer, due_time, NULL);
    status = KeWaitForSingleObject(&sync_timer, Executive, KernelMode, FALSE, &max_wait);
    GEN_CHECK(status, STATUS_SUCCESS, "sync timer fired");
    GEN_CHECK(sync_timer.Header.SignalState, 0, "sync timer auto-reset");

    // --- Timer with very short due time (immediate) ---
    KeInitializeTimerEx(&timer, NotificationTimer);
    due_time.QuadPart = -1; // Practically immediate
    KeSetTimer(&timer, due_time, NULL);
    // Short delay then check
    LARGE_INTEGER short_wait;
    short_wait.QuadPart = -50000; // 5ms
    status = KeWaitForSingleObject(&timer, Executive, KernelMode, FALSE, &short_wait);
    GEN_CHECK(status, STATUS_SUCCESS, "immediate timer fires quickly");

    // The timers live on this stack frame: never leave them in the timer queue.
    KeCancelTimer(&timer);
    KeCancelTimer(&sync_timer);

    TEST_END();
}
