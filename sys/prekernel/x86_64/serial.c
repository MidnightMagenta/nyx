#include <prekernel/arch.h>

#include <sys/types.h>

#include <asi/io.h>

#define COM1_PORT     0x3F8
#define COM1_REG(reg) (u16)(COM1_PORT + reg)

#define COM_R_RX_BUFF                      0
#define COM_W_TX_BUFF                      0
#define COM_RW_INTERUPT_ENABLE_REG         1
#define COM_RW_LEAST_SIGNIFICANT_BYTE_BAUD 0
#define COM_RW_MOST_SIGNIFICANT_BYTE_BAUD  1
#define COM_W_FIFO_CONTROL_REG             2
#define COM_RW_LINE_CONTROL_REG            3
#define COM_RW_MODEM_CONTROL_REG           4
#define COM_R_LINE_STATUS_REG              5

#define COM_LSR_TX_EMPTY 0x20

static bool serial_present;

void prekernel_arch_console_init() {
    outb(COM1_REG(COM_RW_INTERUPT_ENABLE_REG), 0x00);
    outb(COM1_REG(COM_RW_LINE_CONTROL_REG), 0x80);
    outb(COM1_REG(COM_RW_LEAST_SIGNIFICANT_BYTE_BAUD), 0x03);
    outb(COM1_REG(COM_RW_MOST_SIGNIFICANT_BYTE_BAUD), 0x00);
    outb(COM1_REG(COM_RW_LINE_CONTROL_REG), 0x03);
    outb(COM1_REG(COM_W_FIFO_CONTROL_REG), 0xC7);
    outb(COM1_REG(COM_RW_MODEM_CONTROL_REG), 0x1E);

    // loopback test
    outb(COM1_REG(COM_W_TX_BUFF), 0xAE);
    if (inb(COM1_REG(COM_R_RX_BUFF)) != 0xAE) { return; }

    outb(COM1_REG(COM_RW_MODEM_CONTROL_REG), 0x0F);
    serial_present = true;
}

void prekernel_arch_putc(char c) {
    if (!serial_present) { return; }

    while (!(inb(COM1_REG(COM_R_LINE_STATUS_REG)) & COM_LSR_TX_EMPTY)) {}
    outb(COM1_REG(COM_W_TX_BUFF), (u8) c);
}
