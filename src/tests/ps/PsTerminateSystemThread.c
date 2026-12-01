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

static VOID NTAPI terminate_success_thread(PVOID context)
{
    (void)context;
    PsTerminateSystemThread(STATUS_SUCCESS);
}

static VOID NTAPI terminate_custom_code_thread(PVOID context)
{
    (void)context;
    PsTerminateSystemThread((NTSTATUS)0xC000DEAD);
}

static VOID NTAPI terminate_after_work_thread(PVOID context)
{
    // Do some work, then terminate
    volatile ULONG* flag = (volatile ULONG*)context;
    *flag = 1;
    PsTerminateSystemThread(STATUS_SUCCESS);
    // Code after PsTerminateSystemThread should never execute
    *flag = 99;
}

TEST_FUNC(PsTerminateSystemThread)
{
    TEST_BEGIN();

    // --- Basic thread termination with STATUS_SUCCESS ---
    HANDLE thread_handle = NULL;
    NTSTATUS status = PsCreateSystemThread(
        &thread_handle, NULL,
        (PKSTART_ROUTINE)terminate_success_thread, NULL, FALSE
    );
    GEN_CHECK(status, STATUS_SUCCESS, "created success thread");
    if (NT_SUCCESS(status)) {
        status = wait_thread(thread_handle);
        GEN_CHECK(status, STATUS_SUCCESS, "wait for terminated thread");
        NtClose(thread_handle);
    }

    // --- Thread with custom exit code ---
    status = PsCreateSystemThread(
        &thread_handle, NULL,
        (PKSTART_ROUTINE)terminate_custom_code_thread, NULL, FALSE
    );
    if (NT_SUCCESS(status)) {
        status = wait_thread(thread_handle);
        GEN_CHECK(status, STATUS_SUCCESS, "custom code thread done");
        if (status == STATUS_SUCCESS) {
            // PsTerminateSystemThread stores its argument in ETHREAD.ExitStatus
            // (NT PspExitThread; ETHREAD layout from nxdk xboxkrnl.h).
            PVOID thread_object = NULL;
            NTSTATUS ref = ObReferenceObjectByHandle(thread_handle, &PsThreadObjectType, &thread_object);
            GEN_CHECK(ref, STATUS_SUCCESS, "reference terminated thread");
            if (NT_SUCCESS(ref)) {
                GEN_CHECK(((PETHREAD)thread_object)->ExitStatus, (NTSTATUS)0xC000DEAD, "ExitStatus");
                ObfDereferenceObject(thread_object);
            }
        }
        NtClose(thread_handle);
    }

    // --- Code after PsTerminateSystemThread never executes ---
    // static: a thread that outlives a timed-out wait must not write into a dead frame
    static volatile ULONG flag;
    flag = 0;
    status = PsCreateSystemThread(
        &thread_handle, NULL,
        (PKSTART_ROUTINE)terminate_after_work_thread,
        (PVOID)&flag, FALSE
    );
    if (NT_SUCCESS(status)) {
        GEN_CHECK(wait_thread(thread_handle), STATUS_SUCCESS, "thread finished");
        GEN_CHECK(flag, 1, "work done before terminate");
        // If the code after PsTerminateSystemThread ran, flag would be 99
        GEN_CHECK(flag != 99, TRUE, "post-terminate code did not run");
        NtClose(thread_handle);
    }

    // --- Multiple threads terminating concurrently ---
    HANDLE handles[4];
    ULONG i;
    for (i = 0; i < 4; i++) {
        handles[i] = NULL;
        status = PsCreateSystemThread(&handles[i], NULL,
            (PKSTART_ROUTINE)terminate_success_thread, NULL, FALSE);
        GEN_CHECK(status, STATUS_SUCCESS, "created concurrent thread");
        if (!NT_SUCCESS(status)) {
            handles[i] = NULL;
        }
    }
    for (i = 0; i < 4; i++) {
        if (handles[i]) {
            GEN_CHECK(wait_thread(handles[i]), STATUS_SUCCESS, "concurrent thread terminated");
            NtClose(handles[i]);
        }
    }

    TEST_END();
}
