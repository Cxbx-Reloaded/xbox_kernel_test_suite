#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(HalWriteSMCScratchRegister)
{
    TEST_BEGIN();

    // HalWriteSMCScratchRegister replaces the SMC scratch register, which the kernel reads at
    // the next (quick) reboot to choose the boot behaviour. Its previous value cannot be read
    // back through an export, so the write could not be undone.
    TEST_SKIP_END("overwrites SMC boot state that cannot be restored");
}
