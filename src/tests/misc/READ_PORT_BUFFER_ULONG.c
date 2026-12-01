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

TEST_FUNC(READ_PORT_BUFFER_ULONG)
{
    TEST_BEGIN();

    // PCI configuration mechanism #1: select bus 0 / device 0 / function 0 / register 0 (the host
    // bridge, vendor NVIDIA 0x10DE; xemu xbox_pci.c models it as 10DE:02A5) through CONFIG_ADDRESS
    // (0xCF8) and read CONFIG_DATA (0xCFC). Interrupts are disabled and CONFIG_ADDRESS is restored, as
    // the kernel's own PCI accesses (HalReadWritePCISpace) use the same two ports.
    ULONG buf[2] = { 0, 0 };
    ULONG flags = save_flags_cli();
    ULONG saved_address = port_inl(0xCF8);
    port_outl(0xCF8, 0x80000000);
    READ_PORT_BUFFER_ULONG((PULONG)0xCFC, buf, 2);
    port_outl(0xCF8, saved_address);
    restore_flags(flags);

    GEN_CHECK(buf[0] & 0xFFFF, 0x10DE, "vendor ID");
    GEN_CHECK(buf[1], buf[0], "second read equal");
    // needs hardware: the device ID (upper word) is taken from xemu's model only
    GEN_INFO(buf[0] >> 16, "host bridge device ID");

    TEST_END();
}
