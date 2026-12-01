#include <xboxkrnl/xboxkrnl.h>

#include "util/output.h"
#include "assertions/defines.h"

static inline ULONG save_flags_cli(void)
{
    ULONG flags;
    __asm__ __volatile__("pushfl\n popl %0\n cli" : "=r"(flags) : : "memory");
    return flags;
}

static inline void restore_flags(ULONG flags)
{
    __asm__ __volatile__("pushl %0\n popfl" : : "r"(flags) : "memory", "cc");
}

static inline ULONG port_inl(USHORT port)
{
    ULONG ret;
    __asm__ __volatile__("inl %w1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void port_outl(USHORT port, ULONG value)
{
    __asm__ __volatile__("outl %0, %w1" : : "a"(value), "Nd"(port));
}

TEST_FUNC(WRITE_PORT_BUFFER_ULONG)
{
    TEST_BEGIN();

    // Write PCI CONFIG_ADDRESS (0xCF8), which reads back what was written (PCI configuration
    // mechanism #1), then restore it. Interrupts stay disabled meanwhile, as the kernel's own PCI
    // accesses use this port. Nothing is written to CONFIG_DATA.
    ULONG values[2] = { 0x80000004, 0x80000000 };
    ULONG flags = save_flags_cli();
    ULONG saved_address = port_inl(0xCF8);
    WRITE_PORT_BUFFER_ULONG((PULONG)0xCF8, values, 1);
    ULONG readback1 = port_inl(0xCF8);
    // With a count of 2 both values go to the port in order, so the last one remains
    WRITE_PORT_BUFFER_ULONG((PULONG)0xCF8, values, 2);
    ULONG readback2 = port_inl(0xCF8);
    port_outl(0xCF8, saved_address);
    restore_flags(flags);

    GEN_CHECK(readback1, 0x80000004, "CONFIG_ADDRESS after one write");
    GEN_CHECK(readback2, 0x80000000, "CONFIG_ADDRESS after two writes");

    TEST_END();
}
