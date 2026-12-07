#include "menu.h"
#include <stdint.h>

#define UART_DATA (*(volatile uint32_t *)0x04000040)
#define SW_REG (*(volatile uint32_t *)0x04000010)
#define BTN_REG (*(volatile uint32_t *)0x040000d0)
#define BTN_START (1 << 6)

void uart_print(const char *str)
{
    while (*str)
    {
        UART_DATA = *str++;
    }
}

void show_start_menu(void)
{
    uart_print("\033[2J\033[H");
    uart_print("      _____  ___  _____  ___  ___  ___ \r\n");
    uart_print("     |_   _|| __||_   _|| _ \\|_ _|/ __|\r\n");
    uart_print("       | |  | _|   | |  |   / | | \\__ \\\r\n");
    uart_print("       |_|  |___|  |_|  |_|_\\|___||___/\r\n");
    uart_print("\r\n\r\n\r\n\r\n");
    uart_print("           Press BUTTON or SW6 to begin...\r\n");

    /*
    while (!((SW_REG & BTN_START) || (BTN_REG & 1))) {
        __asm__ volatile("nop");
    }
    */
}