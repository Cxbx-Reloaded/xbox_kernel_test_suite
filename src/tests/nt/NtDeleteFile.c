#include <xboxkrnl/xboxkrnl.h>
#include <string.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(NtDeleteFile)
{
    TEST_BEGIN();

    // Create a file to delete (D: is the suite's own writable directory)
    ANSI_STRING name;
    RtlInitAnsiString(&name, "\\??\\D:\\kts_NtDeleteFile.tmp");
    OBJECT_ATTRIBUTES obj_attr;
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);

    IO_STATUS_BLOCK iosb;
    HANDLE file_handle = NULL;
    NTSTATUS status = IoCreateFile(
        &file_handle,
        GENERIC_WRITE | SYNCHRONIZE,
        &obj_attr,
        &iosb,
        NULL,
        FILE_ATTRIBUTE_NORMAL,
        0,
        FILE_OVERWRITE_IF,
        FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE,
        0
    );
    GEN_CHECK(status, STATUS_SUCCESS, "create temp file");

    if (NT_SUCCESS(status)) {
        NtClose(file_handle);

        // Now delete it (NtDeleteFile returns an NTSTATUS)
        status = NtDeleteFile(&obj_attr);
        GEN_CHECK(status, STATUS_SUCCESS, "delete succeeds");

        // Verify it's gone by trying to open
        file_handle = NULL;
        status = NtOpenFile(
            &file_handle,
            GENERIC_READ | SYNCHRONIZE,
            &obj_attr,
            &iosb,
            FILE_SHARE_READ,
            FILE_SYNCHRONOUS_IO_NONALERT
        );
        GEN_CHECK(status, STATUS_OBJECT_NAME_NOT_FOUND, "file gone after delete");
        if (NT_SUCCESS(status)) {
            NtClose(file_handle);
            NtDeleteFile(&obj_attr);
        }
    }

    // --- Delete non-existent file (in an existing directory) ---
    RtlInitAnsiString(&name, "\\??\\D:\\kts_NtDeleteFile_none.tmp");
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);
    status = NtDeleteFile(&obj_attr);
    GEN_CHECK(status, STATUS_OBJECT_NAME_NOT_FOUND, "delete non-existent fails");

    TEST_END();
}
