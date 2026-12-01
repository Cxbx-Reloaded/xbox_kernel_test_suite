#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(HalEnableSecureTrayEject)
{
    TEST_BEGIN();

    // HalEnableSecureTrayEject tells the SMC not to reset the console when the tray is
    // ejected. No export undoes it until the next reboot, and the test cannot observe it.
    TEST_SKIP_END("changes the SMC eject behaviour until reboot and has no observable result");
}
