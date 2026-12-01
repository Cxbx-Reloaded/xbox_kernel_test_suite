#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(NtFsControlFile)
{
    TEST_BEGIN();

    // FSCTLs go to the file system of the file's volume: use a temp file on D: (the suite's
    // own writable directory)
    ANSI_STRING name;
    RtlInitAnsiString(&name, "\\??\\D:\\kts_NtFsControlFile.tmp");
    OBJECT_ATTRIBUTES obj_attr;
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);

    IO_STATUS_BLOCK iosb;
    HANDLE vol_handle = NULL;
    NTSTATUS status = IoCreateFile(&vol_handle, GENERIC_WRITE | GENERIC_READ | SYNCHRONIZE, &obj_attr, &iosb, NULL,
                                   FILE_ATTRIBUTE_NORMAL, 0, FILE_OVERWRITE_IF,
                                   FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE, 0);
    GEN_CHECK(status, STATUS_SUCCESS, "create temp file");

    if (NT_SUCCESS(status)) {
        // Issue an invalid FSCTL - should fail but not crash
        status = NtFsControlFile(
            vol_handle,
            NULL, NULL, NULL,
            &iosb,
            0xDEADBEEF, // bogus FSCTL code
            NULL, 0,
            NULL, 0
        );
        GEN_CHECK(NT_SUCCESS(status), FALSE, "bogus FSCTL fails");

        NtClose(vol_handle);
        status = NtDeleteFile(&obj_attr);
        GEN_CHECK(status, STATUS_SUCCESS, "delete temp file");
    }

    // --- Invalid handle ---
    status = NtFsControlFile(
        (HANDLE)0xDEAD, NULL, NULL, NULL, &iosb,
        0, NULL, 0, NULL, 0
    );
    GEN_CHECK(status, STATUS_INVALID_HANDLE, "invalid handle");

    TEST_END();
}
