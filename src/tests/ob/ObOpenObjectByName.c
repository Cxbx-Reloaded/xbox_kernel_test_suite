#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(ObOpenObjectByName)
{
    TEST_BEGIN();

    // Directory objects have no parse procedure, so the lookup and the type check
    // are done by the object manager itself (NT ObpLookupObjectName, nboxkrnl
    // ObpReferenceObjectByName).
    ANSI_STRING name;
    OBJECT_ATTRIBUTES obj_attr;
    HANDLE handle = NULL;
    NTSTATUS status;

    RtlInitAnsiString(&name, "\\Device");
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);
    status = ObOpenObjectByName(&obj_attr, &ObDirectoryObjectType, NULL, &handle);
    GEN_CHECK(status, STATUS_SUCCESS, "open \\Device directory");
    if (NT_SUCCESS(status)) {
        GEN_CHECK(handle != NULL, TRUE, "got handle");
        NtClose(handle);
    }

    handle = NULL;
    status = ObOpenObjectByName(&obj_attr, &ExEventObjectType, NULL, &handle);
    GEN_CHECK(status, STATUS_OBJECT_TYPE_MISMATCH, "directory opened as event");
    GEN_CHECK(handle, NULL, "no handle on type mismatch");
    if (NT_SUCCESS(status) && handle) {
        NtClose(handle);
    }

    RtlInitAnsiString(&name, "\\Device\\xkts_nonexistent_object");
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);
    handle = NULL;
    status = ObOpenObjectByName(&obj_attr, NULL, NULL, &handle);
    GEN_CHECK(status, STATUS_OBJECT_NAME_NOT_FOUND, "non-existent name");
    if (NT_SUCCESS(status) && handle) {
        NtClose(handle);
    }

    // A device object goes through IoParseDevice; whether that accepts a NULL
    // ParseContext (no open packet) is not documented for the Xbox.
    // needs hardware: status of opening \Device\Harddisk0\Partition0 this way.
    RtlInitAnsiString(&name, "\\Device\\Harddisk0\\Partition0");
    InitializeObjectAttributes(&obj_attr, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);
    handle = NULL;
    status = ObOpenObjectByName(&obj_attr, &IoDeviceObjectType, NULL, &handle);
    GEN_INFO(status, "open Partition0 device, NULL ParseContext");
    if (NT_SUCCESS(status) && handle) {
        NtClose(handle);
    }

    TEST_END();
}
