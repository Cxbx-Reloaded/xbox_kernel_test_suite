#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(HalReadSMCTrayState)
{
    TEST_BEGIN();

    ULONG tray_state = 0;
    ULONG tray_state_change_count = 0;

    NTSTATUS status = HalReadSMCTrayState(&tray_state, &tray_state_change_count);
    GEN_CHECK(status, STATUS_SUCCESS, "status");

    // The state is the SMC tray state (command 0x03); just verify it's in a reasonable range.
    GEN_CHECK(tray_state <= 0xFF, TRUE, "tray state reasonable");
    // needs hardware: the values reported for open/closed/no media/media detected
    GEN_INFO(tray_state, "tray state");

    TEST_END();
}
