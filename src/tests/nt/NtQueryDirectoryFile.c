#include <xboxkrnl/xboxkrnl.h>
#include <string.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(NtQueryDirectoryFile)
{
    TEST_BEGIN();

    // Create a temp directory on D: (the suite's own writable directory) holding one file
    ANSI_STRING dir_name, file_name;
    RtlInitAnsiString(&dir_name, "\\??\\D:\\kts_NtQueryDirectoryFile.dir");
    RtlInitAnsiString(&file_name, "\\??\\D:\\kts_NtQueryDirectoryFile.dir\\kts_entry.txt");
    OBJECT_ATTRIBUTES dir_attr, file_attr;
    InitializeObjectAttributes(&dir_attr, &dir_name, OBJ_CASE_INSENSITIVE, NULL, NULL);
    InitializeObjectAttributes(&file_attr, &file_name, OBJ_CASE_INSENSITIVE, NULL, NULL);

    IO_STATUS_BLOCK iosb;
    HANDLE dir_handle = NULL;
    NTSTATUS status = IoCreateFile(&dir_handle, FILE_LIST_DIRECTORY | SYNCHRONIZE, &dir_attr, &iosb, NULL,
                                   FILE_ATTRIBUTE_NORMAL, FILE_SHARE_READ | FILE_SHARE_WRITE, FILE_OPEN_IF,
                                   FILE_SYNCHRONOUS_IO_NONALERT | FILE_DIRECTORY_FILE, 0);
    GEN_CHECK(status, STATUS_SUCCESS, "create temp directory");
    if (!NT_SUCCESS(status)) {
        TEST_END();
    }

    HANDLE file_handle = NULL;
    status = IoCreateFile(&file_handle, GENERIC_WRITE | SYNCHRONIZE, &file_attr, &iosb, NULL,
                          FILE_ATTRIBUTE_NORMAL, 0, FILE_OVERWRITE_IF,
                          FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE, 0);
    GEN_CHECK(status, STATUS_SUCCESS, "create file in temp directory");

    if (NT_SUCCESS(status)) {
        NtClose(file_handle);

        // Query first directory entry: the only entry is the file just created
        ULONG buffer[128]; // ULONG for alignment
        FILE_DIRECTORY_INFORMATION* dir_info = (FILE_DIRECTORY_INFORMATION*)buffer;
        ANSI_STRING pattern;
        RtlInitAnsiString(&pattern, "*");
        memset(buffer, 0, sizeof(buffer));

        status = NtQueryDirectoryFile(
            dir_handle,
            NULL, // Event
            NULL, // ApcRoutine
            NULL, // ApcContext
            &iosb,
            buffer,
            sizeof(buffer),
            FileDirectoryInformation,
            &pattern,
            TRUE  // RestartScan
        );
        GEN_CHECK(status, STATUS_SUCCESS, "query first entry");

        if (NT_SUCCESS(status)) {
            GEN_CHECK(iosb.Information > 0, TRUE, "got directory data");
            GEN_CHECK(dir_info->FileNameLength, 13, "entry name length");
            GEN_CHECK(dir_info->FileNameLength == 13 && memcmp(dir_info->FileName, "kts_entry.txt", 13) == 0,
                      TRUE, "entry name");
            GEN_CHECK((dir_info->FileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0, FALSE, "entry is a file");

            // Continue the scan: no more entries
            status = NtQueryDirectoryFile(dir_handle, NULL, NULL, NULL, &iosb, buffer, sizeof(buffer),
                                          FileDirectoryInformation, NULL, FALSE);
            GEN_CHECK(status, STATUS_NO_MORE_FILES, "end of directory");
        }

        status = NtDeleteFile(&file_attr);
        GEN_CHECK(status, STATUS_SUCCESS, "delete temp file");
    }

    NtClose(dir_handle);
    status = NtDeleteFile(&dir_attr);
    GEN_CHECK(status, STATUS_SUCCESS, "delete temp directory");

    TEST_END();
}
