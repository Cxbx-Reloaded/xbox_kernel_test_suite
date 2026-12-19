#include <xboxkrnl/xboxkrnl.h>
#include <processthreadsapi.h>
#include <synchapi.h>
#include <handleapi.h>

#include "util/output.h"
#include "assertions/object_type.h"

DWORD NTAPI dummy_thread(
    IN PVOID context
)
{
    return 0;
}

TEST_FUNC(PsThreadObjectType)
{
    TEST_BEGIN();

    test_passed &= assert_object_type(&PsThreadObjectType, 'erhT', FALSE, FALSE, FALSE, TEST_GET_API_NAME);
    HANDLE thread_handle = CreateThread(NULL, 0, dummy_thread, NULL, 0, NULL);
    // CreateThread returns NULL (not INVALID_HANDLE_VALUE) on failure.
    GEN_CHECK(thread_handle, !=, NULL, "thread_handle");
    if (thread_handle != NULL) {
        test_passed &= assert_object_header_type(&PsThreadObjectType, thread_handle);
        // Bounded wait, so a thread that never exits fails the check instead of
        // hanging the whole run.
        DWORD wait = WaitForSingleObject(thread_handle, 5000);
        GEN_CHECK(wait, ==, WAIT_OBJECT_0, "thread exited");
        BOOL close = CloseHandle(thread_handle);
        GEN_CHECK(close, ==, TRUE, "close handle");
    }

    TEST_END();
}
