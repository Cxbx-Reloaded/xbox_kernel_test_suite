#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(HalClearSoftwareInterrupt)
{
    TEST_BEGIN();

    // Clear APC software interrupt - should be safe when none pending
    HalClearSoftwareInterrupt(APC_LEVEL);

    // Clearing a request has no result this test can observe.
    TEST_SKIP_END("no observable result; only checked that the call returns");
}
