#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(IoSetIoCompletion)
{
    TEST_BEGIN();

    // IoSetIoCompletion queues a completion packet to an I/O completion object;
    // NtRemoveIoCompletion dequeues it (NT semantics, without the Quota argument).
    HANDLE port = NULL;
    NTSTATUS status = NtCreateIoCompletion(&port, GENERIC_ALL, NULL, 0);
    GEN_CHECK(status, STATUS_SUCCESS, "NtCreateIoCompletion");
    if (!NT_SUCCESS(status)) {
        TEST_END();
    }

    PVOID port_object = NULL;
    status = ObReferenceObjectByHandle(port, &IoCompletionObjectType, &port_object);
    GEN_CHECK(status, STATUS_SUCCESS, "reference completion object");
    if (NT_SUCCESS(status)) {
        status = IoSetIoCompletion(port_object, (PVOID)0x1234, (PVOID)0x5678, STATUS_BUFFER_OVERFLOW, 42);
        GEN_CHECK(status, STATUS_SUCCESS, "IoSetIoCompletion");

        PVOID key = NULL;
        PVOID apc = NULL;
        IO_STATUS_BLOCK iosb;
        iosb.Status = STATUS_PENDING;
        iosb.Information = 0;
        LARGE_INTEGER timeout;
        timeout.QuadPart = -10000000LL; // 1 s, bounded
        status = NtRemoveIoCompletion(port, &key, &apc, &iosb, &timeout);
        GEN_CHECK(status, STATUS_SUCCESS, "NtRemoveIoCompletion gets the packet");
        if (status == STATUS_SUCCESS) {
            GEN_CHECK(key, (PVOID)0x1234, "KeyContext");
            GEN_CHECK(apc, (PVOID)0x5678, "ApcContext");
            GEN_CHECK(iosb.Status, STATUS_BUFFER_OVERFLOW, "IoStatus.Status");
            GEN_CHECK(iosb.Information, 42, "IoStatus.Information");
        }

        // The queue is empty again.
        timeout.QuadPart = 0;
        status = NtRemoveIoCompletion(port, &key, &apc, &iosb, &timeout);
        GEN_CHECK(status, STATUS_TIMEOUT, "queue empty after removal");

        ObfDereferenceObject(port_object);
    }

    NtClose(port);
    TEST_END();
}
