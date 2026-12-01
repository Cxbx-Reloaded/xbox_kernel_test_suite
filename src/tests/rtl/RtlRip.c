#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(RtlRip)
{
    TEST_BEGIN();

    // RtlRip reports a fatal "RIP" condition: it prints the message and then breaks into the kernel
    // debugger (nboxkrnl's RtlRip prints a back trace and shuts the system down). It has no result a
    // test could check, and without a debugger it can stop the console.
    TEST_SKIP_END("terminates or breaks into the debugger");
}
