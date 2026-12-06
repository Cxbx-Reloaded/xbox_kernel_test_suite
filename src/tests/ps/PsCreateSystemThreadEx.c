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

static volatile ULONG threadex_ran = 0;

static VOID NTAPI test_threadex_proc(PKSTART_ROUTINE StartRoutine, PVOID StartContext)
{
    threadex_ran = 1;
    (void)StartRoutine;
    (void)StartContext;
    PsTerminateSystemThread(STATUS_SUCCESS);
}

TEST_FUNC(PsCreateSystemThreadEx)
{
    TEST_BEGIN();

    HANDLE thread_handle = NULL;
    threadex_ran = 0;

    NTSTATUS status = PsCreateSystemThreadEx(
        &thread_handle,
        0,             // ThreadExtensionSize
        3 * PAGE_SIZE, // KernelStackSize
        0,             // TlsDataSize
        NULL,          // ThreadId
        NULL,          // StartRoutine (optional: passed on to SystemRoutine)
        NULL,          // StartContext (passed on to SystemRoutine)
        FALSE,         // CreateSuspended
        FALSE,         // DebuggerThread
        (PKSYSTEM_ROUTINE)test_threadex_proc // SystemRoutine (required)
    );
    GEN_CHECK(status, ==, STATUS_SUCCESS, "thread created");

    if (NT_SUCCESS(status)) {
        GEN_CHECK(wait_thread(thread_handle), ==, STATUS_SUCCESS, "thread finished");
        GEN_CHECK(threadex_ran, ==, 1, "thread executed");
        NtClose(thread_handle);
    }

    TEST_END();
}
