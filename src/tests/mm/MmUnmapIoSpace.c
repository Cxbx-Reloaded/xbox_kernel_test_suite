#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

TEST_FUNC(MmUnmapIoSpace)
{
    TEST_BEGIN();

    // --- Device memory (NV2A) ---
    // Device addresses may be returned 1:1 from a permanent mapping, so unmapping them has no
    // observable effect; only check the pair returns.
    PHYSICAL_ADDRESS phys_addr = 0xFD000000; // NV2A

    PVOID mapped = MmMapIoSpace(phys_addr, PAGE_SIZE, PAGE_READWRITE | PAGE_NOCACHE);
    GEN_CHECK(mapped != NULL, TRUE, "mapped for unmap test");
    if (mapped) {
        MmUnmapIoSpace(mapped, PAGE_SIZE);
    }

    // --- RAM page: MmMapIoSpace builds a new mapping, MmUnmapIoSpace removes it ---
    PVOID mem = MmAllocateContiguousMemory(PAGE_SIZE);
    GEN_CHECK(mem != NULL, TRUE, "contiguous page for RAM mapping");
    if (mem) {
        *(volatile ULONG*)mem = 0x5A5AA5A5;
        PHYSICAL_ADDRESS ram_phys = MmGetPhysicalAddress(mem);
        mapped = MmMapIoSpace(ram_phys, PAGE_SIZE, PAGE_READWRITE);
        GEN_CHECK(mapped != NULL, TRUE, "map RAM page");
        if (mapped) {
            GEN_CHECK(*(volatile ULONG*)mapped, 0x5A5AA5A5, "mapping shows the same page");
            MmUnmapIoSpace(mapped, PAGE_SIZE);
            GEN_CHECK(MmIsAddressValid(mapped), FALSE, "mapping removed");
        }
        // The original mapping is untouched
        GEN_CHECK(*(volatile ULONG*)mem, 0x5A5AA5A5, "original mapping intact");
        MmFreeContiguousMemory(mem);
    }

    TEST_END();
}
