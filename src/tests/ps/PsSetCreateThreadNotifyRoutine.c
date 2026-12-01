#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

// Bounded wait for a thread we created (5 s), so a kernel whose thread never
// finishes fails the check instead of hanging the whole run.
static NTSTATUS wait_thread(HANDLE thread_handle)
{
    LARGE_INTEGER timeout;
    timeout.QuadPart = -50000000LL;
    return NtWaitForSingleObject(thread_handle, FALSE, &timeout);
}

static volatile ULONG create_notify_count = 0;
static volatile ULONG destroy_notify_count = 0;
static volatile HANDLE last_created_id = NULL;

static VOID NTAPI thread_notify_routine(PETHREAD Thread, HANDLE ThreadId, BOOLEAN Create)
{
    (void)Thread;
    if (Create) {
        create_notify_count++;
        last_created_id = ThreadId;
    } else {
        destroy_notify_count++;
    }
}

static VOID NTAPI notify_test_thread(PVOID context)
{
    (void)context;
    PsTerminateSystemThread(STATUS_SUCCESS);
}

TEST_FUNC(PsSetCreateThreadNotifyRoutine)
{
    TEST_BEGIN();

    // The Xbox kernel has a small fixed table of notify routines (8 in nboxkrnl
    // and Cxbx-R, STATUS_INSUFFICIENT_RESOURCES when full) and no way to remove one.
    // Register exactly once per run: the routine is a static function of this XBE,
    // so it stays valid for the XBE's lifetime, and it only bumps counters.
    static BOOLEAN registered = FALSE;
    NTSTATUS status = STATUS_SUCCESS;
    if (!registered) {
        status = PsSetCreateThreadNotifyRoutine(thread_notify_routine);
        GEN_CHECK(status, STATUS_SUCCESS, "register notify");
        registered = NT_SUCCESS(status);
    }
    last_created_id = NULL;

    if (registered) {
        ULONG before_create = create_notify_count;
        ULONG before_destroy = destroy_notify_count;

        // --- Create thread: should trigger create notification ---
        HANDLE thread_handle = NULL;
        status = PsCreateSystemThread(&thread_handle, NULL,
            (PKSTART_ROUTINE)notify_test_thread, NULL, FALSE);
        GEN_CHECK(status, STATUS_SUCCESS, "create thread");
        if (NT_SUCCESS(status)) {
            GEN_CHECK(wait_thread(thread_handle), STATUS_SUCCESS, "thread finished");
            NtClose(thread_handle);
        }

        GEN_CHECK(create_notify_count > before_create, TRUE, "create notify fired");
        GEN_CHECK(destroy_notify_count > before_destroy, TRUE, "destroy notify fired");
        GEN_CHECK(last_created_id != NULL, TRUE, "ThreadId non-NULL");

        // --- Create multiple threads: count increases ---
        ULONG before = create_notify_count;
        for (ULONG i = 0; i < 3; i++) {
            thread_handle = NULL;
            status = PsCreateSystemThread(&thread_handle, NULL,
                (PKSTART_ROUTINE)notify_test_thread, NULL, FALSE);
            GEN_CHECK(status, STATUS_SUCCESS, "create thread");
            if (NT_SUCCESS(status)) {
                GEN_CHECK(wait_thread(thread_handle), STATUS_SUCCESS, "thread finished");
                NtClose(thread_handle);
            }
        }
        GEN_CHECK(create_notify_count >= before + 3, TRUE, "3 more creates notified");
    }

    // Note: the Xbox kernel has no PsRemoveCreateThreadNotifyRoutine; the routine
    // stays registered for the rest of the run (see above).

    TEST_END();
}
