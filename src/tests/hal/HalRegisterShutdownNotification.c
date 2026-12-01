#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

static volatile ULONG shutdown_called = 0;

static VOID NTAPI shutdown_callback(PHAL_SHUTDOWN_REGISTRATION ShutdownRegistration)
{
    (void)ShutdownRegistration;
    shutdown_called++;
}

static VOID NTAPI shutdown_callback2(PHAL_SHUTDOWN_REGISTRATION ShutdownRegistration)
{
    (void)ShutdownRegistration;
    shutdown_called += 10;
}

// The registrations are static: if an unregister fails, the kernel's list must not keep pointers into
// a stack frame that is gone by the time the suite reboots.
static HAL_SHUTDOWN_REGISTRATION reg;
static HAL_SHUTDOWN_REGISTRATION reg2;

static BOOLEAN is_linked(PLIST_ENTRY entry)
{
    return entry->Flink != NULL && entry->Blink != NULL &&
           entry->Flink->Blink == entry && entry->Blink->Flink == entry;
}

TEST_FUNC(HalRegisterShutdownNotification)
{
    TEST_BEGIN();

    PLIST_ENTRY prev, next;

    // --- Register: the registration is linked into the kernel's list ---
    reg.NotificationRoutine = shutdown_callback;
    reg.Priority = 0;
    reg.ListEntry.Flink = NULL;
    reg.ListEntry.Blink = NULL;

    HalRegisterShutdownNotification(&reg, TRUE);
    GEN_CHECK(is_linked(&reg.ListEntry), TRUE, "registered entry linked");

    // --- Unregister: the neighbours are linked to each other again ---
    prev = reg.ListEntry.Blink;
    next = reg.ListEntry.Flink;
    HalRegisterShutdownNotification(&reg, FALSE);
    GEN_CHECK(prev->Flink == next && next->Blink == prev, TRUE, "unregistered entry unlinked");

    // --- Register/unregister multiple times ---
    HalRegisterShutdownNotification(&reg, TRUE);
    HalRegisterShutdownNotification(&reg, FALSE);
    HalRegisterShutdownNotification(&reg, TRUE);
    GEN_CHECK(is_linked(&reg.ListEntry), TRUE, "re-registered entry linked");
    prev = reg.ListEntry.Blink;
    next = reg.ListEntry.Flink;
    HalRegisterShutdownNotification(&reg, FALSE);
    GEN_CHECK(prev->Flink == next && next->Blink == prev, TRUE, "re-registered entry unlinked");

    // --- Two registrations with different priorities ---
    reg.Priority = 5;
    reg2.NotificationRoutine = shutdown_callback2;
    reg2.Priority = 10;
    HalRegisterShutdownNotification(&reg, TRUE);
    HalRegisterShutdownNotification(&reg2, TRUE);
    GEN_CHECK(is_linked(&reg.ListEntry), TRUE, "first of two linked");
    GEN_CHECK(is_linked(&reg2.ListEntry), TRUE, "second of two linked");
    // needs hardware: whether the higher priority entry is placed directly before the lower one
    // (nboxkrnl inserts before the first entry of lower priority)
    GEN_INFO(reg2.ListEntry.Flink == &reg.ListEntry, "priority 10 directly before priority 5");

    prev = reg2.ListEntry.Blink;
    next = reg2.ListEntry.Flink;
    HalRegisterShutdownNotification(&reg2, FALSE);
    GEN_CHECK(prev->Flink == next && next->Blink == prev, TRUE, "second of two unlinked");
    GEN_CHECK(is_linked(&reg.ListEntry), TRUE, "first still linked");
    prev = reg.ListEntry.Blink;
    next = reg.ListEntry.Flink;
    HalRegisterShutdownNotification(&reg, FALSE);
    GEN_CHECK(prev->Flink == next && next->Blink == prev, TRUE, "first of two unlinked");

    // No callback may have run: nothing shut down.
    GEN_CHECK(shutdown_called, 0, "no notification called");

    // Note: We cannot actually trigger shutdown to verify callbacks fire
    // without rebooting the system.

    TEST_END();
}
