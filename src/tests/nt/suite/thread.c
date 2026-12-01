#include <xboxkrnl/xboxkrnl.h>
#include <processthreadsapi.h> // for CreateThread
#include <stdio.h> // for snprintf

#include "util/output.h"
#include "util/misc.h"
#include "util/thread.h"
#include "util/exception.h"
#include "assertions/defines.h"

typedef struct {
    BOOL terminate;
    ULONG counter;
    HANDLE hEventThread;
    HANDLE hEventMain;
} thread_sync_counter_s;

typedef NTSTATUS (NTAPI *threadFuncAPI)(HANDLE, PULONG);

typedef struct _thread_test {
    // Previous status check
    BOOL addThreadCounter;        // 0 or 1
    NTSTATUS expected_statusWait; // STATUS_TIMEOUT or STATUS_WAIT_0
    // Next status task
    threadFuncAPI nextFuncAPI;    // NtResumeThread or NtSuspendThread
    // Don't need individual check status value, it is always STATUS_SUCCESS or
    // STATUS_INVALID_HANDLE for wrong handle input
    ULONG expected_suspendCount;  // Return suspend count after call
    ULONG expected_threadCounter; // counter + addThreadCounter dynamic
    ULONG return_threadCounter;
    DWORD return_statusWait;
    ULONG return_suspendCount;
} thread_test;

static DWORD NTAPI NtResumeSuspendThread_sync(void* arg)
{
    thread_sync_counter_s* thread_data = (thread_sync_counter_s*)arg;
    NTSTATUS status;
    while (1) {
        THREAD_DUO_EVENTS_WAIT(thread_data, thread_data->hEventThread, status);

        thread_data->counter++;

        // Let other thread to run
        THREAD_DUO_EVENTS_SET(thread_data->hEventMain);
    }
    return 0;
}

static BOOL NtResumeSuspendThreadInline(const char* test_name, BOOL suspend, thread_test* thread_tests, unsigned total)
{
    ASSERT_HEADER(test_name);

    HANDLE hEventMain, hEventThread;
    THREAD_DUO_EVENTS_CREATE(hEventMain, hEventThread, FALSE);

    thread_sync_counter_s thread_data = {
        .terminate = FALSE,
        .counter = 0,
        .hEventThread = hEventThread,
        .hEventMain = hEventMain
    };

    ULONG old_suspend_count, counter = 0;
    NTSTATUS status, status_try;

    if (suspend) {
        status = NtSuspendThread(NULL, NULL);
        GEN_CHECK(status, STATUS_INVALID_HANDLE, "status");
        status = NtSuspendThread((HANDLE)0xDEADBEEF, NULL);
        GEN_CHECK(status, STATUS_INVALID_HANDLE, "status");
    }
    else {
        status = NtResumeThread(NULL, NULL);
        GEN_CHECK(status, STATUS_INVALID_HANDLE, "status");
        status = NtResumeThread((HANDLE)0xDEADBEEF, NULL);
        GEN_CHECK(status, STATUS_INVALID_HANDLE, "status");
    }

    HANDLE hThread = CreateThread(NULL, 0, NtResumeSuspendThread_sync, (void*)&thread_data, (suspend ? CREATE_SUSPENDED : 0), NULL);
    GEN_CHECK(hThread != NULL, TRUE, "valid handle");
    if (!hThread) {
        print("  ERROR: Did not create thread");
        TEST_FAILED();
        THREAD_DUO_EVENTS_DESTROY(hEventMain, hEventThread);
        ASSERT_FOOTER(test_name);
    }

    // Run list of tests
    for (unsigned i =  0; i < total; i++) {
        thread_test* test = &thread_tests[i];
        THREAD_DUO_EVENTS_SET(hEventThread);

        // Can only check previous state begin
        THREAD_DUO_EVENTS_WAIT_GET_STATUS(hEventMain, test->return_statusWait);

        test->expected_threadCounter = counter += test->addThreadCounter;
        test->return_threadCounter = thread_data.counter;
        // Can only check previous state end

        if (test->nextFuncAPI) {
            status = test->nextFuncAPI(hThread, &old_suspend_count);
            test->return_suspendCount = old_suspend_count;
            GEN_CHECK(status, STATUS_SUCCESS, "status");
        }
    }

    GEN_CHECK_ARRAY_MEMBER(thread_tests, return_threadCounter, expected_threadCounter, total, "thread_tests");
    GEN_CHECK_ARRAY_MEMBER(thread_tests, expected_statusWait, return_statusWait, total, "thread_tests");
    GEN_CHECK_ARRAY_MEMBER(thread_tests, expected_suspendCount, return_suspendCount, total, "thread_tests");

    if (suspend) {
        // Test for maximum suspended count limit
        ULONG suspend_count = 0, suspend_count_old;
        BOOL is_caught = FALSE;
        status = STATUS_SUCCESS;
        __try {
            do {
                status_try = NtSuspendThread(hThread, &suspend_count);
                if (!NT_SUCCESS(status_try)) {
                    // If a failed status is received, then don't increment the count
                    break;
                }
                suspend_count++; // We want to get up-to-date count instead of previous count from called function
            } while (suspend_count < 0x80);
            is_caught = -1;
        }
        // We should not be able to catch exception here since NtSuspendThread does catch KeSuspendThread's thrown exception
        __except (GetExceptionStatus(&status, EXCEPTION_EXECUTE_HANDLER)) {
            // If an exception is caught, then don't increment the count
            is_caught = TRUE;
        }
        GEN_CHECK(is_caught, -1, "is_caught");
        GEN_CHECK(suspend_count, 0x7F, "suspend_count_current");
        GEN_CHECK(status_try, STATUS_SUSPEND_COUNT_EXCEEDED, "status");
        GEN_CHECK(status, STATUS_SUCCESS, "status_exception");

        (void)NtResumeThread(hThread, &suspend_count); // Require to get the updated suspend count which will start decrement from here.
        do {
            suspend_count_old = suspend_count;
            (void)NtResumeThread(hThread, &suspend_count);
        } while (suspend_count < suspend_count_old);
        GEN_CHECK(suspend_count, 0, "suspend_count");
    }

    // End of test, tell the other thread to terminate
    thread_data.terminate = TRUE;
    THREAD_DUO_EVENTS_SET(hEventThread);

    // Perform the clean up process requirement
    THREAD_DUO_EVENTS_DESTROY_THREAD_WAIT(hThread);
    THREAD_DUO_EVENTS_DESTROY(hEventMain, hEventThread);
    ASSERT_FOOTER(test_name);
}

// Static, not on the stack: if a kernel never delivers the APC, a later alertable wait must not
// write into a dead stack frame.
static volatile ULONG NtQueueApcThread_calls;
static PVOID NtQueueApcThread_args[3];

static VOID NTAPI NtQueueApcThread_routine(PVOID Arg1, PVOID Arg2, PVOID Arg3)
{
    NtQueueApcThread_args[0] = Arg1;
    NtQueueApcThread_args[1] = Arg2;
    NtQueueApcThread_args[2] = Arg3;
    NtQueueApcThread_calls++;
}

TEST_FUNC(NtQueueApcThread)
{
    TEST_BEGIN();

    // NtQueueApcThread queues a user-mode APC; it runs when the thread does a user-mode
    // alertable wait, which then returns STATUS_USER_APC (nxdk's SleepEx relies on this).
    NtQueueApcThread_calls = 0;
    NTSTATUS status = NtQueueApcThread((HANDLE)-2 /* NtCurrentThread */, NtQueueApcThread_routine,
                                       (PVOID)0x1111, (PVOID)0x2222, (PVOID)0x3333);
    GEN_CHECK(status, STATUS_SUCCESS, "queue to current thread");
    GEN_CHECK(NtQueueApcThread_calls, 0, "not run before alertable wait");

    if (NT_SUCCESS(status)) {
        LARGE_INTEGER delay;
        delay.QuadPart = -10000LL * 100; // 100 ms
        status = KeDelayExecutionThread(UserMode, TRUE, &delay);
        GEN_CHECK(status, STATUS_USER_APC, "alertable wait returns STATUS_USER_APC");
        GEN_CHECK(NtQueueApcThread_calls, 1, "APC ran once");
        GEN_CHECK(NtQueueApcThread_args[0], (PVOID)0x1111, "arg1");
        GEN_CHECK(NtQueueApcThread_args[1], (PVOID)0x2222, "arg2");
        GEN_CHECK(NtQueueApcThread_args[2], (PVOID)0x3333, "arg3");
    }

    status = NtQueueApcThread((HANDLE)0xDEADBEEF, NtQueueApcThread_routine, NULL, NULL, NULL);
    GEN_CHECK(status, STATUS_INVALID_HANDLE, "invalid handle");

    TEST_END();
}

TEST_FUNC(NtResumeThread)
{
    TEST_BEGIN();

    thread_test thread_tests[] = {
        // Verify if the thread is running then suspend the thread
        { .addThreadCounter = 1, .expected_statusWait = STATUS_WAIT_0, .nextFuncAPI = NtSuspendThread, .expected_suspendCount = 0},
        // Verify if the thread is suspended then suspend the thread again
        { .addThreadCounter = 0, .expected_statusWait = STATUS_TIMEOUT, .nextFuncAPI = NtSuspendThread, .expected_suspendCount = 1},
        // Verify if the thread is suspended then try resume the thread
        { .addThreadCounter = 0, .expected_statusWait = STATUS_TIMEOUT, .nextFuncAPI = NtResumeThread, .expected_suspendCount = 2},
        // Verify if the thread is suspended then resume the thread
        { .addThreadCounter = 0, .expected_statusWait = STATUS_TIMEOUT, .nextFuncAPI = NtResumeThread, .expected_suspendCount = 1},
        // Verify if the thread is resumed then try resume the thread again
        { .addThreadCounter = 1, .expected_statusWait = STATUS_WAIT_0, .nextFuncAPI = NtResumeThread, .expected_suspendCount = 0},
    };

    char api_name_i[0x20];
    for (unsigned i = 0; i< 10; i++) {
        snprintf(api_name_i, ARRAY_SIZE(api_name_i), "%s[%d]", TEST_GET_API_NAME, i);
        TEST_GET_VAR &= NtResumeSuspendThreadInline(api_name_i, FALSE, thread_tests, ARRAY_SIZE(thread_tests));
    }

    TEST_END();
}

TEST_FUNC(NtSuspendThread)
{
    TEST_BEGIN();

    thread_test thread_tests[] = {
        // Verify if the thread is suspended then resume the thread
        { .addThreadCounter = 0, .expected_statusWait = STATUS_TIMEOUT, .nextFuncAPI = NtResumeThread, .expected_suspendCount = 1},
        // Verify if the thread is running then try resume the thread
        { .addThreadCounter = 1, .expected_statusWait = STATUS_WAIT_0, .nextFuncAPI = NtResumeThread, .expected_suspendCount = 0},
        // Verify if the thread is running then try resume the thread again
        { .addThreadCounter = 1, .expected_statusWait = STATUS_WAIT_0, .nextFuncAPI = NtResumeThread, .expected_suspendCount = 0},
        // Verify if the thread is running then suspend the thread
        { .addThreadCounter = 1, .expected_statusWait = STATUS_WAIT_0, .nextFuncAPI = NtSuspendThread, .expected_suspendCount = 0},
        // Verify if the thread is suspended then try suspend the thread
        { .addThreadCounter = 0, .expected_statusWait = STATUS_TIMEOUT, .nextFuncAPI = NtSuspendThread, .expected_suspendCount = 1},
        // Verify if the thread is suspended then try resume the thread
        { .addThreadCounter = 0, .expected_statusWait = STATUS_TIMEOUT, .nextFuncAPI = NtResumeThread, .expected_suspendCount = 2},
        // Verify if the thread is suspended then resume the thread
        { .addThreadCounter = 0, .expected_statusWait = STATUS_TIMEOUT, .nextFuncAPI = NtResumeThread, .expected_suspendCount = 1},
        // Verify if the thread is running then try resume the thread
        { .addThreadCounter = 1, .expected_statusWait = STATUS_WAIT_0, .nextFuncAPI = NtResumeThread, .expected_suspendCount = 0},
    };

    char api_name_i[0x20];
    for (unsigned i = 0; i< 10; i++) {
        snprintf(api_name_i, ARRAY_SIZE(api_name_i), "%s[%d]", TEST_GET_API_NAME, i);
        TEST_GET_VAR &= NtResumeSuspendThreadInline(api_name_i, TRUE, thread_tests, ARRAY_SIZE(thread_tests));
    }

    TEST_END();
}
