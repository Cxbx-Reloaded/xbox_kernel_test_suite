#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(HalIsResetOrShutdownPending)
{
    TEST_BEGIN();

    // Nothing has requested a reset or shutdown while the suite runs.
    BOOLEAN pending = HalIsResetOrShutdownPending();
    GEN_CHECK(pending, FALSE, "no reset or shutdown pending");

    TEST_END();
}
