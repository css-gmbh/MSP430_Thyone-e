#include "board.h"
#include "thyone.h"

#include <msp430.h>

/*
 * MSP430FR2433 Thyone-e host — hardware bring-up + data TX demo.
 *
 * board_init() configures clocks, digital I/O, ADC A0, and UCA1 UART.
 * thyone_send_u16x8() sends one CMD_BROADCAST_DATA_REQ with 8 uint16 values.
 */

int main(void)
{
    static const uint16_t demo[THYONE_U16_COUNT] = {
        0x0001U, 0x0002U, 0x0003U, 0x0004U,
        0x0005U, 0x0006U, 0x0007U, 0x0008U,
    };

    board_init();

    /* Brief green blink to show init completed. */
    board_led_green(1);
    __delay_cycles(BOARD_MCLK_HZ / 4UL);
    board_led_green(0);

    /* One broadcast of eight LE uint16 values over Thyone-e command UART. */
    (void)thyone_send_u16x8(demo);

    for (;;) {
        __bis_SR_register(LPM0_bits | GIE);
        __no_operation();
    }
}
