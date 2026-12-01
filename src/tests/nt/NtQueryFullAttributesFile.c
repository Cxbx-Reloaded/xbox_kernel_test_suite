#include <xboxkrnl/xboxkrnl.h>
#include <string.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(NtQueryFullAttributesFile)
{
    TEST_BEGIN();

    OBJECT_ATTRIBUTES obj_attr;
    ANSI_STRING name;
    IO_STATUS_BLOCK iosb;
    HANDLE handle = NULL;
    FILE_NETWORK_OPEN_INFORMATION info;

    // --- Temp file of known size on D: (the suite's own writable directory) ---
    RtlInitAnsiString(&name, "\\??\\D:\\kts_NtQueryFullAttributesFile.tmp");
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);
    NTSTATUS status = IoCreateFile(&handle, GENERIC_WRITE | SYNCHRONIZE, &obj_attr, &iosb, NULL,
                                   FILE_ATTRIBUTE_NORMAL, 0, FILE_OVERWRITE_IF,
                                   FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE, 0);
    GEN_CHECK(status, STATUS_SUCCESS, "create temp file");
    if (NT_SUCCESS(status)) {
        CHAR buf[123];
        memset(buf, 'Q', sizeof(buf));
        status = NtWriteFile(handle, NULL, NULL, NULL, &iosb, buf, sizeof(buf), NULL);
        GEN_CHECK(status, STATUS_SUCCESS, "write 123 bytes");
        NtClose(handle);

        memset(&info, 0, sizeof(info));
        status = NtQueryFullAttributesFile(&obj_attr, &info);
        GEN_CHECK(status, STATUS_SUCCESS, "query file");
        if (NT_SUCCESS(status)) {
            GEN_CHECK(info.EndOfFile.QuadPart, 123, "file EndOfFile");
            GEN_CHECK((info.FileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0, FALSE, "file is not a directory");
        }

        status = NtDeleteFile(&obj_attr);
        GEN_CHECK(status, STATUS_SUCCESS, "delete temp file");
    }

    // --- Temp directory ---
    RtlInitAnsiString(&name, "\\??\\D:\\kts_NtQueryFullAttributesFile.dir");
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);
    handle = NULL;
    status = IoCreateFile(&handle, FILE_LIST_DIRECTORY | SYNCHRONIZE, &obj_attr, &iosb, NULL,
                          FILE_ATTRIBUTE_NORMAL, 0, FILE_OPEN_IF,
                          FILE_SYNCHRONOUS_IO_NONALERT | FILE_DIRECTORY_FILE, 0);
    GEN_CHECK(status, STATUS_SUCCESS, "create temp directory");
    if (NT_SUCCESS(status)) {
        NtClose(handle);

        memset(&info, 0, sizeof(info));
        status = NtQueryFullAttributesFile(&obj_attr, &info);
        GEN_CHECK(status, STATUS_SUCCESS, "query directory");
        if (NT_SUCCESS(status)) {
            GEN_CHECK((info.FileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0, TRUE, "is directory");
        }

        status = NtDeleteFile(&obj_attr);
        GEN_CHECK(status, STATUS_SUCCESS, "delete temp directory");
    }

    // --- Non-existent file ---
    RtlInitAnsiString(&name, "\\??\\D:\\kts_NtQueryFullAttributesFile_none.tmp");
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);
    status = NtQueryFullAttributesFile(&obj_attr, &info);
    GEN_CHECK(status, STATUS_OBJECT_NAME_NOT_FOUND, "non-existent fails");

    TEST_END();
}
