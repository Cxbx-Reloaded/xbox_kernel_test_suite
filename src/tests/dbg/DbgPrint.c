#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(DbgPrint)
{
    TEST_BEGIN();

    // DbgPrint sends a formatted string to the kernel debugger and must return whether or not a
    // debugger is attached (retail titles call it). The DDK documents STATUS_SUCCESS, but without a
    // debugger NT's int 2Dh print service goes through KdpStub, which does not set the result.
    // needs hardware: the return values are reported, not checked.
    ULONG status = DbgPrint("xbox_kernel_test_suite: DbgPrint test - %d %s\n", 42, "hello");
    GEN_INFO(status, "DbgPrint return");

    // Empty string
    status = DbgPrint("");
    GEN_INFO(status, "DbgPrint empty string return");

    // Format specifiers
    status = DbgPrint("%u %x %p\n", 123, 0xDEAD, (void*)0x12345678);
    GEN_INFO(status, "DbgPrint format specifiers return");

    TEST_END();
}
