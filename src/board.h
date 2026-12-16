#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

/*
 * MSP430FR2433 board bring-up for the Thyone-e host.
 *
 * Pin map (datasheet SLASE59):
 *   P1.4, P1.7  digital inputs with internal pull-up
 *   P2.7        digital input, no pull-up
 *   P1.0        ADC channel A0
 *   P2.5        UCA1RXD
 *   P2.6        UCA1TXD
 *   P1.5        green LED (active high)
 *   P1.6        red LED (active high)
 *
 * Clock: MCLK = SMCLK = 8 MHz (DCOCLKDIV / FLL, REFO reference).
 * UART:  115200 8N1 on eUSCI_A1 (Thyone-e default).
 */

#define BOARD_MCLK_HZ 8000000UL

/* LED helpers — active high: 1 turns the LED on. */
void board_led_green(uint8_t on);
void board_led_red(uint8_t on);

/* Start a single conversion on A0; returns 0..1023 (10-bit). */
uint16_t board_adc_read_a0(void);

/*
 * Blocking write on eUSCI_A1 (Thyone-e UART). Returns after the last stop bit.
 * Call only after board_init().
 */
void board_uart_write(const uint8_t *data, uint16_t len);

/*
 * Stop the watchdog, set clocks, configure GPIO / ADC / UART, then clear
 * LOCKLPM5. Safe to call once from main before enabling interrupts.
 */
void board_init(void);

#endif
