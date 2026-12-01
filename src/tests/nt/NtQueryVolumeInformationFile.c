#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(NtQueryVolumeInformationFile)
{
    TEST_BEGIN();

    // Volume information can be queried through any file on the volume: create a temp file
    // on D: (the suite's own writable directory)
    ANSI_STRING name;
    RtlInitAnsiString(&name, "\\??\\D:\\kts_NtQueryVolumeInformationFile.tmp");
    OBJECT_ATTRIBUTES obj_attr;
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);

    IO_STATUS_BLOCK iosb;
    HANDLE file_handle = NULL;
    NTSTATUS status = IoCreateFile(&file_handle, GENERIC_WRITE | GENERIC_READ | SYNCHRONIZE, &obj_attr, &iosb, NULL,
                                   FILE_ATTRIBUTE_NORMAL, 0, FILE_OVERWRITE_IF,
                                   FILE_SYNCHRONOUS_IO_NONALERT | FILE_NON_DIRECTORY_FILE, 0);
    GEN_CHECK(status, STATUS_SUCCESS, "create temp file");

    if (NT_SUCCESS(status)) {
        // Query FileFsSizeInformation
        FILE_FS_SIZE_INFORMATION size_info;
        status = NtQueryVolumeInformationFile(
            file_handle, &iosb,
            &size_info, sizeof(size_info),
            FileFsSizeInformation
        );
        GEN_CHECK(status, STATUS_SUCCESS, "query size info");
        if (NT_SUCCESS(status)) {
            GEN_CHECK(size_info.TotalAllocationUnits.QuadPart > 0, TRUE, "total units > 0");
            GEN_CHECK(size_info.SectorsPerAllocationUnit > 0, TRUE, "sectors/unit > 0");
            GEN_CHECK(size_info.BytesPerSector > 0, TRUE, "bytes/sector > 0");
        }

        NtClose(file_handle);
        status = NtDeleteFile(&obj_attr);
        GEN_CHECK(status, STATUS_SUCCESS, "delete temp file");
    }

    TEST_END();
}
