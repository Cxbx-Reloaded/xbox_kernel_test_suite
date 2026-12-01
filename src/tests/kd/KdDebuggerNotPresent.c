#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(KdDebuggerNotPresent)
{
    TEST_BEGIN();

    // KdDebuggerNotPresent is a BOOLEAN exported variable
    // It should be either TRUE or FALSE (valid boolean)
    BOOLEAN not_present = KdDebuggerNotPresent;
    GEN_CHECK(not_present == TRUE || not_present == FALSE, TRUE, "valid boolean value");

    // KdDebuggerNotPresent is not simply !KdDebuggerEnabled: on NT the debugger can be enabled while
    // no host debugger is connected (KdDebuggerEnabled TRUE, KdDebuggerNotPresent TRUE), so the two
    // are only reported.
    GEN_INFO(not_present, "KdDebuggerNotPresent");
    GEN_INFO(KdDebuggerEnabled, "KdDebuggerEnabled");

    TEST_END();
}
