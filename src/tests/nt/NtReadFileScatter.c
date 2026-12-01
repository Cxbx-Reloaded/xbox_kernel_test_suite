#include <xboxkrnl/xboxkrnl.h>
#include <string.h>

#include "util/output.h"
#include "assertions/defines.h"

// Completes an I/O on an asynchronous handle with a bounded wait. Returns FALSE if the I/O is
// still pending (its buffers must then not be freed).
static BOOL scatter_wait_io(NTSTATUS* status, HANDLE event, PIO_STATUS_BLOCK iosb)
{
    if (*status == STATUS_PENDING) {
        LARGE_INTEGER timeout;
        timeout.QuadPart = -10000000LL * 5; // 5 seconds
        if (NtWaitForSingleObject(event, FALSE, &timeout) != STATUS_SUCCESS) {
            return FALSE;
        }
        *status = iosb->Status;
    }
    return TRUE;
}

TEST_FUNC(NtReadFileScatter)
{
    TEST_BEGIN();

    // NtReadFileScatter reads file data into page-sized, page-aligned buffers from a file opened
    // without intermediate buffering; length and offset must be sector multiples. The handle is
    // opened for asynchronous I/O (the Win32 ReadFileScatter requirement), so the test does not
    // depend on whether synchronous handles are accepted.

    ANSI_STRING name;
    RtlInitAnsiString(&name, "\\??\\D:\\kts_NtReadFileScatter.tmp");
    OBJECT_ATTRIBUTES obj_attr;
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);

    HANDLE event = NULL;
    NTSTATUS status = NtCreateEvent(&event, NULL, NotificationEvent, FALSE);
    GEN_CHECK(status, STATUS_SUCCESS, "create event");
    if (!NT_SUCCESS(status)) {
        TEST_END();
    }

    IO_STATUS_BLOCK iosb;
    HANDLE file_handle = NULL;
    status = IoCreateFile(
        &file_handle,
        GENERIC_WRITE | GENERIC_READ,
        &obj_attr,
        &iosb,
        NULL,
        FILE_ATTRIBUTE_NORMAL,
        0,
        FILE_OVERWRITE_IF,
        FILE_NO_INTERMEDIATE_BUFFERING | FILE_NON_DIRECTORY_FILE,
        0
    );
    GEN_CHECK(status, STATUS_SUCCESS, "create temp file");

    if (NT_SUCCESS(status)) {
        BOOL io_done = TRUE;
        // Write 2 pages: first 'S', second 'T'
        PVOID write_buf = MmAllocateContiguousMemory(PAGE_SIZE * 2);
        PVOID buf1 = MmAllocateContiguousMemory(PAGE_SIZE);
        PVOID buf2 = MmAllocateContiguousMemory(PAGE_SIZE);
        GEN_CHECK(write_buf != NULL && buf1 != NULL && buf2 != NULL, TRUE, "allocate page buffers");

        if (write_buf && buf1 && buf2) {
            memset(write_buf, 'S', PAGE_SIZE);
            memset((BYTE*)write_buf + PAGE_SIZE, 'T', PAGE_SIZE);
            LARGE_INTEGER offset;
            offset.QuadPart = 0;
            NtClearEvent(event);
            memset(&iosb, 0, sizeof(iosb));
            status = NtWriteFile(file_handle, event, NULL, NULL, &iosb,
                                 write_buf, PAGE_SIZE * 2, &offset);
            io_done = scatter_wait_io(&status, event, &iosb);
            GEN_CHECK(io_done, TRUE, "write completed");
            GEN_CHECK(status, STATUS_SUCCESS, "write 2 pages");

            if (io_done && NT_SUCCESS(status)) {
                memset(buf1, 0, PAGE_SIZE);
                memset(buf2, 0, PAGE_SIZE);

                FILE_SEGMENT_ELEMENT segments[3];
                segments[0].Buffer = buf1;
                segments[1].Buffer = buf2;
                segments[2].Buffer = NULL; // terminator

                offset.QuadPart = 0;
                NtClearEvent(event);
                memset(&iosb, 0, sizeof(iosb));
                status = NtReadFileScatter(
                    file_handle, event, NULL, NULL,
                    &iosb, segments, PAGE_SIZE * 2, &offset
                );
                io_done = scatter_wait_io(&status, event, &iosb);
                GEN_CHECK(io_done, TRUE, "scatter read completed");
                GEN_CHECK(status, STATUS_SUCCESS, "scatter read");

                if (io_done && NT_SUCCESS(status)) {
                    GEN_CHECK((ULONG)iosb.Information, PAGE_SIZE * 2, "bytes read");
                    GEN_CHECK(memcmp(buf1, write_buf, PAGE_SIZE), 0, "scatter page 1");
                    GEN_CHECK(memcmp(buf2, (BYTE*)write_buf + PAGE_SIZE, PAGE_SIZE), 0, "scatter page 2");
                }
            }
        }

        // Buffers of an I/O that did not complete must stay allocated
        if (io_done) {
            if (buf1) MmFreeContiguousMemory(buf1);
            if (buf2) MmFreeContiguousMemory(buf2);
            if (write_buf) MmFreeContiguousMemory(write_buf);
        }
        NtClose(file_handle);
        status = NtDeleteFile(&obj_attr);
        GEN_CHECK(status, STATUS_SUCCESS, "delete temp file");
    }

    NtClose(event);

    TEST_END();
}
