#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KeSetPriorityProcess)
{
    TEST_BEGIN();

    // Get current process via thread's ApcState
    PKPROCESS process = KeGetCurrentThread()->ApcState.Process;
    GEN_CHECK(process != NULL, TRUE, "got current process");

    if (process) {
        // Returns the previous process base priority
        SCHAR base_before = process->BasePriority;
        LONG old_priority = KeSetPriorityProcess(process, 8); // NORMAL_BASE_PRIORITY
        GEN_CHECK(old_priority, base_before, "returns previous base priority");
        GEN_CHECK(process->BasePriority, 8, "base priority set");
        // needs hardware: the title process base priority (nboxkrnl: NORMAL_BASE_PRIORITY 8)
        GEN_INFO(base_before, "process base priority before");

        // Restore
        KeSetPriorityProcess(process, old_priority);
        GEN_CHECK(process->BasePriority, base_before, "base priority restored");
    }

    TEST_END();
}
