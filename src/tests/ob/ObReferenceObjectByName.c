#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(ObReferenceObjectByName)
{
    TEST_BEGIN();

    // ObReferenceObjectByName looks up an object by its path in the object namespace.

    // --- Look up a well-known device object ---
    ANSI_STRING name;
    RtlInitAnsiString(&name, "\\Device\\Harddisk0\\Partition0");

    PVOID object = NULL;
    NTSTATUS status = ObReferenceObjectByName(
        &name,
        OBJ_CASE_INSENSITIVE,
        &IoDeviceObjectType,
        NULL,  // ParseContext
        &object
    );

    if (NT_SUCCESS(status)) {
        GEN_CHECK(object != NULL, TRUE, "partition0 object returned");

        // Verify we can read the object header
        POBJECT_HEADER header = OBJECT_TO_OBJECT_HEADER(object);
        GEN_CHECK(header->PointerCount > 0, TRUE, "valid refcount");
        GEN_CHECK(header->Type, &IoDeviceObjectType, "type is IoDeviceObjectType");

        ObfDereferenceObject(object);
    } else {
        // needs hardware: IoParseDevice with a NULL ParseContext may refuse the lookup.
        GEN_INFO(status, "Partition0 lookup status");
    }

    // --- Non-existent object ---
    RtlInitAnsiString(&name, "\\Device\\NonExistentDevice12345");
    object = NULL;
    status = ObReferenceObjectByName(
        &name,
        OBJ_CASE_INSENSITIVE,
        &IoDeviceObjectType,
        NULL,
        &object
    );
    GEN_CHECK(status, STATUS_OBJECT_NAME_NOT_FOUND, "non-existent device fails");
    GEN_CHECK(object, NULL, "object NULL on failure");

    // --- Wrong object type for an existing object ---
    RtlInitAnsiString(&name, "\\Device\\Harddisk0\\Partition0");
    object = NULL;
    status = ObReferenceObjectByName(
        &name,
        OBJ_CASE_INSENSITIVE,
        &ExEventObjectType, // Wrong type for a device
        NULL,
        &object
    );
    // Must not succeed. Whether the parse procedure or the type check refuses it
    // (and so which status) is not documented.
    GEN_CHECK(NT_SUCCESS(status), FALSE, "device looked up as event fails");
    GEN_INFO(status, "device looked up as event status"); // needs hardware: exact status
    if (NT_SUCCESS(status)) {
        ObfDereferenceObject(object);
    }

    // --- Directory object (no parse procedure): plain lookup and type check ---
    RtlInitAnsiString(&name, "\\Device");
    object = NULL;
    status = ObReferenceObjectByName(&name, OBJ_CASE_INSENSITIVE, &ObDirectoryObjectType, NULL, &object);
    GEN_CHECK(status, STATUS_SUCCESS, "\\Device directory found");
    if (NT_SUCCESS(status)) {
        GEN_CHECK(OBJECT_TO_OBJECT_HEADER(object)->Type, &ObDirectoryObjectType, "directory header type");
        ObfDereferenceObject(object);
    }
    object = NULL;
    status = ObReferenceObjectByName(&name, OBJ_CASE_INSENSITIVE, &ExEventObjectType, NULL, &object);
    GEN_CHECK(status, STATUS_OBJECT_TYPE_MISMATCH, "directory looked up as event");
    if (NT_SUCCESS(status)) {
        ObfDereferenceObject(object);
    }

    TEST_END();
}
