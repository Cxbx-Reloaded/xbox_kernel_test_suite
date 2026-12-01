#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(ObMakeTemporaryObject)
{
    TEST_BEGIN();

    // A named permanent object keeps its name after its last handle is closed;
    // ObMakeTemporaryObject clears the permanent flag and, with no handles left,
    // removes the name (NT ObMakeTemporaryObject/ObpDeleteNameCheck; nboxkrnl
    // ObMakeTemporaryObject).
    PVOID object = NULL;
    ANSI_STRING name;
    RtlInitAnsiString(&name, "\\??\\xkts_temp_obj");

    OBJECT_ATTRIBUTES obj_attr;
    InitializeObjectAttributes(&obj_attr, &name, OBJ_PERMANENT, NULL, NULL);

    NTSTATUS status = ObCreateObject(&ExEventObjectType, &obj_attr, sizeof(KEVENT), &object);
    GEN_CHECK(status, STATUS_SUCCESS, "ObCreateObject named permanent event");
    if (!NT_SUCCESS(status) || !object) {
        TEST_END();
    }
    KeInitializeEvent((PKEVENT)object, NotificationEvent, FALSE);

    HANDLE handle = NULL;
    status = ObInsertObject(object, &obj_attr, 0, &handle);
    GEN_CHECK(status, STATUS_SUCCESS, "ObInsertObject");
    if (!NT_SUCCESS(status)) {
        // ObInsertObject dereferences the object on failure.
        TEST_END();
    }
    NtClose(handle);

    // Permanent: still reachable by name with no handle open.
    PVOID found = NULL;
    status = ObReferenceObjectByName(&name, OBJ_CASE_INSENSITIVE, &ExEventObjectType, NULL, &found);
    GEN_CHECK(status, STATUS_SUCCESS, "permanent object found after last handle closed");
    GEN_CHECK(found, object, "found object");
    if (!NT_SUCCESS(status)) {
        // Without a reference we must not touch the object.
        TEST_END();
    }

    ObMakeTemporaryObject(found);
    ObfDereferenceObject(found); // last reference: the object is deleted

    found = NULL;
    status = ObReferenceObjectByName(&name, OBJ_CASE_INSENSITIVE, &ExEventObjectType, NULL, &found);
    GEN_CHECK(status, STATUS_OBJECT_NAME_NOT_FOUND, "name removed after ObMakeTemporaryObject");
    if (NT_SUCCESS(status) && found) {
        ObfDereferenceObject(found);
    }

    TEST_END();
}
