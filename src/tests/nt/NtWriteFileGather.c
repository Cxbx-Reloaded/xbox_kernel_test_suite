#include <xboxkrnl/xboxkrnl.h>
#include <string.h>

#include "util/output.h"
#include "assertions/defines.h"

// nxdk declares NtWriteFileGather as returning BOOLEAN, but like NtReadFileScatter it returns
// an NTSTATUS; call it through a correctly typed pointer so the full status is seen.
typedef NTSTATUS (NTAPI *NtWriteFileGather_t)(HANDLE, HANDLE, PIO_APC_ROUTINE, PVOID, PIO_STATUS_BLOCK,
                                              PFILE_SEGMENT_ELEMENT, ULONG, PLARGE_INTEGER);

// Completes an I/O on an asynchronous handle with a bounded wait. Returns FALSE if the I/O is
// still pending (its buffers must then not be freed).
static BOOL gather_wait_io(NTSTATUS* status, HANDLE event, PIO_STATUS_BLOCK iosb)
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

TEST_FUNC(NtWriteFileGather)
{
    TEST_BEGIN();

    // NtWriteFileGather writes from page-sized, page-aligned buffers to a file opened without
    // intermediate buffering; length and offset must be sector multiples. The handle is opened
    // for asynchronous I/O (the Win32 ReadFileScatter/WriteFileGather requirement), so the
    // test does not depend on whether synchronous handles are accepted.

    ANSI_STRING name;
    RtlInitAnsiString(&name, "\\??\\D:\\kts_NtWriteFileGather.tmp");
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
        PVOID buf1 = MmAllocateContiguousMemory(PAGE_SIZE);
        PVOID buf2 = MmAllocateContiguousMemory(PAGE_SIZE);
        PVOID read_buf = MmAllocateContiguousMemory(PAGE_SIZE * 2);
        GEN_CHECK(buf1 != NULL && buf2 != NULL && read_buf != NULL, TRUE, "allocate page buffers");

        if (buf1 && buf2 && read_buf) {
            memset(buf1, 'G', PAGE_SIZE);
            memset(buf2, 'H', PAGE_SIZE);
            memset(read_buf, 0, PAGE_SIZE * 2);

            FILE_SEGMENT_ELEMENT segments[3];
            segments[0].Buffer = buf1;
            segments[1].Buffer = buf2;
            segments[2].Buffer = NULL;

            LARGE_INTEGER offset;
            offset.QuadPart = 0;
            NtClearEvent(event);
            memset(&iosb, 0, sizeof(iosb));
            status = ((NtWriteFileGather_t)NtWriteFileGather)(
                file_handle, event, NULL, NULL,
                &iosb, segments, PAGE_SIZE * 2, &offset
            );
            io_done = gather_wait_io(&status, event, &iosb);
            GEN_CHECK(io_done, TRUE, "gather write completed");
            GEN_CHECK(status, STATUS_SUCCESS, "gather write");

            if (io_done && NT_SUCCESS(status)) {
                GEN_CHECK((ULONG)iosb.Information, PAGE_SIZE * 2, "bytes written");

                // Read back with a plain read: page 1 from buf1, page 2 from buf2
                offset.QuadPart = 0;
                NtClearEvent(event);
                memset(&iosb, 0, sizeof(iosb));
                status = NtReadFile(file_handle, event, NULL, NULL, &iosb, read_buf, PAGE_SIZE * 2, &offset);
                io_done = gather_wait_io(&status, event, &iosb);
                GEN_CHECK(io_done, TRUE, "read back completed");
                GEN_CHECK(status, STATUS_SUCCESS, "read back");
                if (io_done && NT_SUCCESS(status)) {
                    GEN_CHECK(memcmp(read_buf, buf1, PAGE_SIZE), 0, "page 1 contents");
                    GEN_CHECK(memcmp((BYTE*)read_buf + PAGE_SIZE, buf2, PAGE_SIZE), 0, "page 2 contents");
                }
            }
        }

        // Buffers of an I/O that did not complete must stay allocated
        if (io_done) {
            if (buf1) MmFreeContiguousMemory(buf1);
            if (buf2) MmFreeContiguousMemory(buf2);
            if (read_buf) MmFreeContiguousMemory(read_buf);
        }
        NtClose(file_handle);
        status = NtDeleteFile(&obj_attr);
        GEN_CHECK(status, STATUS_SUCCESS, "delete temp file");
    }

    NtClose(event);

    TEST_END();
}
