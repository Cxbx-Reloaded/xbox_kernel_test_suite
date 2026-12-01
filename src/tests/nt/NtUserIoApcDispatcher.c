#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(NtUserIoApcDispatcher)
{
    TEST_BEGIN();

    // NtUserIoApcDispatcher is the user-mode APC routine the I/O manager queues for I/O that
    // completes with a Win32-style completion routine. Its handling of ApcContext and the
    // IO_STATUS_BLOCK is not documented, so it cannot be called directly with known-correct
    // arguments.

    TEST_SKIP_END("internal I/O APC routine; arguments it expects are undocumented");
}
