#include "board.h"

#include <msp430.h>

/*
 * MSP430FR2433 Thyone-e host — hardware bring-up entry point.
 *
 * board_init() configures clocks, digital I/O, ADC A0, and UCA1 UART.
 * The loop idles in LPM0; application logic can replace this later.
 */

int main(void)
{
    board_init();

    /* Brief green blink to show init completed; then idle. */
    board_led_green(1);
    __delay_cycles(BOARD_MCLK_HZ / 4UL);
    board_led_green(0);

    for (;;) {
        __bis_SR_register(LPM0_bits | GIE);
        __no_operation();
    }
}
