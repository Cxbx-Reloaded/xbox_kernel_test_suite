#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(RtlAssert)
{
    TEST_BEGIN();

    // RtlAssert has no observable result other than debugger interaction: NT's RtlAssert prints the
    // assertion and loops on DbgPrompt("Break, Ignore, Terminate...") and DbgBreakPoint (ReactOS
    // rtl/assert.c), and nboxkrnl's RtlAssert ends with int 3. Without a kernel debugger that can hang
    // the console or raise an unhandled breakpoint, so it is not called here.
    TEST_SKIP_END("would prompt the kernel debugger or raise a breakpoint");
}
