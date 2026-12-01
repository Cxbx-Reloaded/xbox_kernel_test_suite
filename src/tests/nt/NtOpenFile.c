#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(NtOpenFile)
{
    TEST_BEGIN();

    // Create a temp file on D: (the suite's own writable directory), then open it
    ANSI_STRING name;
    RtlInitAnsiString(&name, "\\??\\D:\\kts_NtOpenFile.tmp");
    OBJECT_ATTRIBUTES obj_attr;
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);

    IO_STATUS_BLOCK iosb;
    HANDLE file_handle = NULL;
    NTSTATUS status = IoCreateFile(&file_handle, GENERIC_WRITE | SYNCHRONIZE, &obj_attr, &iosb, NULL,
                                   FILE_ATTRIBUTE_NORMAL, 0, FILE_OVERWRITE_IF,
                                   FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE, 0);
    GEN_CHECK(status, STATUS_SUCCESS, "create temp file");

    if (NT_SUCCESS(status)) {
        NtClose(file_handle);

        file_handle = NULL;
        status = NtOpenFile(
            &file_handle,
            GENERIC_READ | SYNCHRONIZE,
            &obj_attr,
            &iosb,
            FILE_SHARE_READ,
            FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE
        );
        GEN_CHECK(status, STATUS_SUCCESS, "open existing file");
        if (NT_SUCCESS(status)) {
            GEN_CHECK(file_handle != NULL, TRUE, "handle valid");
            GEN_CHECK((ULONG)iosb.Information, FILE_OPENED, "iosb.Information = FILE_OPENED");
            NtClose(file_handle);
        }

        status = NtDeleteFile(&obj_attr);
        GEN_CHECK(status, STATUS_SUCCESS, "delete temp file");
    }

    // --- Non-existent file ---
    RtlInitAnsiString(&name, "\\??\\D:\\kts_NtOpenFile_none.tmp");
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);
    file_handle = NULL;
    status = NtOpenFile(
        &file_handle,
        GENERIC_READ | SYNCHRONIZE,
        &obj_attr,
        &iosb,
        FILE_SHARE_READ,
        FILE_SYNCHRONOUS_IO_NONALERT
    );
    GEN_CHECK(status, STATUS_OBJECT_NAME_NOT_FOUND, "non-existent fails");
    if (NT_SUCCESS(status)) {
        NtClose(file_handle);
    }

    TEST_END();
}
