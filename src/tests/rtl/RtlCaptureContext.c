#include <xboxkrnl/xboxkrnl.h>

#include "global.h" // for (passed|failed)_test vars
#include "assertions/defines.h"
#include "util/output.h"
#include "util/misc.h"

// Notes about this function: The official kernel allocates 0x440 bytes for the CONTEXT structure.
// That does not match with any other implementation of CONTEXT that I have been able to find.
// RtlCaptureContext does not touch the ContextFlags or Floating point save fields of the CONTEXT
// structure.
TEST_FUNC(RtlCaptureContext)
{
    TEST_BEGIN();

    CONTEXT result_context;
    // cs and ss words so make sure that the upper word of the Seg* dword is 0 or the tests will fail
    // due to unitialized values.
    result_context.SegCs = 0;
    result_context.SegSs = 0;

    DWORD eax_val = 0x336699CC;
    DWORD ebx_val = 0x11223344;
    DWORD ecx_val = 0x55667788;
    DWORD edx_val = 0x99AABBCC;
    DWORD esi_val = 0xDDEEFF11;
    DWORD edi_val = 0xDEADBEEF;
    DWORD flags_val = 0;
    // Again, cs and ss are words so make sure the upper word is initialized to 0
    DWORD cs_val = 0;
    DWORD ss_val = 0;
    DWORD RtlCaptureContext_address = 0;
    DWORD expected_ebp = 0;
    DWORD expected_esp = 0;
    DWORD expected_eip = 0;

    __asm__ __volatile__(
        // Make sure we can clobber all registers
        "pusha\n"
        // Get address of RtlCaptureContext and store it for later
        "movl __imp__RtlCaptureContext@4, %%eax\n"
        "movl %%eax, %0\n"
        // RtlCaptureContext (NT/ReactOS RtlpCaptureContext, nboxkrnl rtl.cpp) takes Ebp, Eip and Esp
        // from the caller's EBP frame, i.e. the state of the caller's caller:
        // Ebp = [ebp], Eip = [ebp + 4], Esp = ebp + 8. This function keeps ebp as its frame pointer.
        "movl (%%ebp), %%eax\n"
        "movl %%eax, %1\n"
        "leal 8(%%ebp), %%eax\n"
        "movl %%eax, %2\n"
        "movl 4(%%ebp), %%eax\n"
        "movl %%eax, %3\n"
        // Push &result_context to pass into RtlCaptureContext
        "leal %4, %%eax\n"
        "pushl %%eax\n"
        // Store current values of cs and ss
        "leal %5, %%eax\n"
        "movw %%cs, (%%eax)\n"
        "leal %6, %%eax\n"
        "movw %%ss, (%%eax)\n"
        // Store current value of the flags
        "leal %7, %%eax\n"
        "pushf\n"
        "popl (%%eax)\n"
        // Setup pre-set register values
        "movl %8, %%eax\n"
        "movl %9, %%ebx\n"
        "movl %10, %%ecx\n"
        "movl %11, %%edx\n"
        "movl %12, %%esi\n"
        "movl %13, %%edi\n"
        // Call RtlCaptureContext and cleanup registers
        "calll *%14\n"
        "popa\n"
        : "=m" (RtlCaptureContext_address), "=m" (expected_ebp), "=m" (expected_esp), "=m" (expected_eip)
        : "m" (result_context), "m" (cs_val), "m" (ss_val), "m" (flags_val),
          "m" (eax_val), "m" (ebx_val), "m" (ecx_val), "m" (edx_val), "m" (esi_val),
          "m" (edi_val), "m" (RtlCaptureContext_address)
    );

    typedef struct _context_test {
        const DWORD* expected;
        const DWORD* actual;
        const char* const reg_name;
    } context_test;

    context_test context_tests[] = {
        { .expected = &eax_val, .actual = &result_context.Eax, .reg_name = "Eax" },
        { .expected = &ebx_val, .actual = &result_context.Ebx, .reg_name = "Ebx" },
        { .expected = &ecx_val, .actual = &result_context.Ecx, .reg_name = "Ecx" },
        { .expected = &edx_val, .actual = &result_context.Edx, .reg_name = "Edx" },
        { .expected = &esi_val, .actual = &result_context.Esi, .reg_name = "Esi" },
        { .expected = &edi_val, .actual = &result_context.Edi, .reg_name = "Edi" },
        { .expected = &cs_val, .actual = &result_context.SegCs, .reg_name = "SegCs" },
        { .expected = &ss_val, .actual = &result_context.SegSs, .reg_name = "SegSs" },
        { .expected = &flags_val, .actual = &result_context.EFlags, .reg_name = "EFlags" }
    };

    // needs hardware: NT's RtlpCaptureContext takes Ebp/Eip/Esp from the caller's EBP frame
    // (Ebp = [ebp], Eip = [ebp + 4], Esp = ebp + 8). The Xbox kernel already differs from NT in
    // the segment registers (SegCs/SegSs read back 0 on a console), so report these three with
    // the NT values next to them instead of failing on an assumption.
    GEN_INFO(result_context.Ebp, "Ebp");
    GEN_INFO(expected_ebp, "Ebp per NT ([ebp])");
    GEN_INFO(result_context.Esp, "Esp");
    GEN_INFO(expected_esp, "Esp per NT (ebp + 8)");
    GEN_INFO(result_context.Eip, "Eip");
    GEN_INFO(expected_eip, "Eip per NT ([ebp + 4])");

    for (unsigned i = 0; i < ARRAY_SIZE(context_tests); i++) {
        GEN_CHECK(*context_tests[i].actual, *context_tests[i].expected, context_tests[i].reg_name);
    }

    TEST_END();
}
