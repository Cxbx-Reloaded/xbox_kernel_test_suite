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

static volatile ULONG thread_ran = 0;
static volatile ULONG thread_context_value = 0;

static VOID NTAPI test_thread_proc(PVOID context)
{
    thread_context_value = (ULONG)(ULONG_PTR)context;
    thread_ran = 1;
    PsTerminateSystemThread(STATUS_SUCCESS);
}

static VOID NTAPI test_thread_irql(PVOID context)
{
    // Thread should start at PASSIVE_LEVEL
    KIRQL irql = KeGetCurrentIrql();
    *(volatile KIRQL*)context = irql;
    PsTerminateSystemThread(STATUS_SUCCESS);
}

TEST_FUNC(PsCreateSystemThread)
{
    TEST_BEGIN();

    // --- Basic thread creation and execution ---
    HANDLE thread_handle = NULL;
    thread_ran = 0;
    thread_context_value = 0;

    NTSTATUS status = PsCreateSystemThread(
        &thread_handle,
        NULL,  // ThreadAttributes
        (PKSTART_ROUTINE)test_thread_proc,
        (PVOID)0x42,  // Context
        FALSE  // DebugStack
    );
    GEN_CHECK(status, ==, STATUS_SUCCESS, "thread created");
    GEN_CHECK(thread_handle, !=, NULL, "handle not NULL");

    if (NT_SUCCESS(status)) {
        // Wait for thread to finish
        status = wait_thread(thread_handle);
        GEN_CHECK(status, ==, STATUS_SUCCESS, "wait for thread");
        GEN_CHECK(thread_ran, ==, 1, "thread executed");
        GEN_CHECK(thread_context_value, ==, 0x42, "context passed correctly");
        NtClose(thread_handle);
    }

    // --- Context value is properly forwarded (different values) ---
    thread_ran = 0;
    thread_context_value = 0;
    status = PsCreateSystemThread(
        &thread_handle, NULL,
        (PKSTART_ROUTINE)test_thread_proc,
        (PVOID)0xDEADBEEF, FALSE
    );
    if (NT_SUCCESS(status)) {
        GEN_CHECK(wait_thread(thread_handle), ==, STATUS_SUCCESS, "thread finished");
        GEN_CHECK(thread_context_value, ==, 0xDEADBEEF, "large context value");
        NtClose(thread_handle);
    }

    // --- NULL context ---
    thread_ran = 0;
    thread_context_value = 0xFFFF;
    status = PsCreateSystemThread(
        &thread_handle, NULL,
        (PKSTART_ROUTINE)test_thread_proc,
        NULL, FALSE
    );
    if (NT_SUCCESS(status)) {
        GEN_CHECK(wait_thread(thread_handle), ==, STATUS_SUCCESS, "thread finished");
        GEN_CHECK(thread_ran, ==, 1, "thread ran with NULL context");
        GEN_CHECK(thread_context_value, ==, 0, "NULL context received");
        NtClose(thread_handle);
    }

    // --- Thread starts at PASSIVE_LEVEL ---
    // static: a thread that outlives a timed-out wait must not write into a dead frame
    static volatile KIRQL thread_irql;
    thread_irql = 0xFF;
    status = PsCreateSystemThread(
        &thread_handle, NULL,
        (PKSTART_ROUTINE)test_thread_irql,
        (PVOID)&thread_irql, FALSE
    );
    if (NT_SUCCESS(status)) {
        GEN_CHECK(wait_thread(thread_handle), ==, STATUS_SUCCESS, "thread finished");
        GEN_CHECK(thread_irql, ==, PASSIVE_LEVEL, "thread starts at PASSIVE_LEVEL");
        NtClose(thread_handle);
    }

    TEST_END();
}
