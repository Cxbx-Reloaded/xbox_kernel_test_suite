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

static inline UCHAR port_inb(USHORT port)
{
    UCHAR ret;
    __asm__ __volatile__("inb %w1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void port_outb(USHORT port, UCHAR value)
{
    __asm__ __volatile__("outb %0, %w1" : : "a"(value), "Nd"(port));
}

TEST_FUNC(WRITE_PORT_BUFFER_UCHAR)
{
    TEST_BEGIN();

    // Write the master 8259 PIC's interrupt mask register (port 0x21), which reads back what was
    // written, then restore it. Only an extra mask bit is set (never an IRQ unmasked), and
    // interrupts stay disabled until the original mask is back.
    ULONG flags = save_flags_cli();
    UCHAR saved_mask = port_inb(0x21);
    UCHAR new_mask = saved_mask;
    for (unsigned bit = 0; bit < 8; bit++) {
        if (!(saved_mask & (1u << bit))) {
            new_mask = (UCHAR)(saved_mask | (1u << bit));
            break;
        }
    }
    UCHAR values[2] = { new_mask, saved_mask };
    WRITE_PORT_BUFFER_UCHAR((PUCHAR)0x21, values, 1);
    UCHAR readback1 = port_inb(0x21);
    WRITE_PORT_BUFFER_UCHAR((PUCHAR)0x21, values, 2);
    UCHAR readback2 = port_inb(0x21);
    port_outb(0x21, saved_mask);
    restore_flags(flags);

    GEN_CHECK(readback1, new_mask, "PIC mask after one write");
    GEN_CHECK(readback2, saved_mask, "PIC mask after two writes");

    TEST_END();
}
