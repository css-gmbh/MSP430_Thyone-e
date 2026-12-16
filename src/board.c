#include "board.h"

#include <msp430.h>

/*
 * 115200 baud @ 8 MHz SMCLK, oversampling (UCOS16 = 1).
 * TI Family User's Guide recommended: UCBRx = 4, UCBRFx = 5, UCBRSx = 0x55.
 */
#define UART_UCBRW   4U
#define UART_UCMCTLW (UCOS16 | (5U << 4) | (0x55U << 8))

/* FLLN for 8 MHz: (243 + 1) * 32768 Hz = 7995392 Hz ≈ 8 MHz. */
#define FLLN_8MHZ 243U

#define LED_GREEN_BIT BIT5
#define LED_RED_BIT   BIT6
#define DIN_PULLUP    (BIT4 | BIT7) /* P1.4, P1.7 */
#define DIN_FLOAT     BIT7          /* P2.7 */

static void clock_init_8mhz(void)
{
    /*
     * One FRAM wait state is required above 8 MHz; keep NWAITS_0 at 8 MHz.
     * Unlock CS, lock FLL to REFO, select 8 MHz DCO range.
     */
    FRCTL0 = FRCTLPW | NWAITS_0;

    __bis_SR_register(SCG0);
    CSCTL3 |= SELREF__REFOCLK;
    CSCTL0 = 0;
    CSCTL1 = DCOFTRIMEN | DCOFTRIM_3 | DCORSEL_3;
    CSCTL2 = FLLD_0 | FLLN_8MHZ;
    __delay_cycles(3);
    __bic_SR_register(SCG0);

    while ((CSCTL7 & (FLLUNLOCK0 | FLLUNLOCK1)) != 0) {
    }

    CSCTL4 = SELMS__DCOCLKDIV | SELA__REFOCLK;
    CSCTL5 = (CSCTL5 & (unsigned int)~(DIVM0 | DIVM1 | DIVM2 | DIVS0 | DIVS1 | SMCLKOFF))
             | DIVM__1 | DIVS__1;
}

static void gpio_init(void)
{
    /*
     * Unused pins driven low as outputs to avoid floating inputs.
     * Configured before LOCKLPM5 is cleared (high-Z until then).
     */
    P1OUT = DIN_PULLUP; /* pull-ups selected via P1REN below; LEDs off */
    P1DIR = (uint8_t)~(DIN_PULLUP | BIT0); /* P1.0 ADC, P1.4/P1.7 inputs */
    P1REN = DIN_PULLUP;
    P1SEL0 &= (uint8_t)~(DIN_PULLUP | LED_GREEN_BIT | LED_RED_BIT);
    P1SEL1 &= (uint8_t)~(DIN_PULLUP | LED_GREEN_BIT | LED_RED_BIT);

    /* Green P1.5 / red P1.6 are outputs (already in P1DIR above). */
    P1DIR |= LED_GREEN_BIT | LED_RED_BIT;
    P1OUT &= (uint8_t)~(LED_GREEN_BIT | LED_RED_BIT);

    /* P2.7 input, no pull; other P2 pins output low except UART mux pins. */
    P2OUT = 0;
    P2DIR = (uint8_t)~(DIN_FLOAT | BIT5 | BIT6);
    P2REN &= (uint8_t)~DIN_FLOAT;
    P2SEL0 &= (uint8_t)~DIN_FLOAT;
    P2SEL1 &= (uint8_t)~DIN_FLOAT;

    /* Park unused Port 3 pins as outputs low. */
    P3OUT = 0;
    P3DIR = 0xFF;

    /*
     * P1.0 → ADC A0: ADCPCTL0 disables the digital input buffer.
     * Keep P1.0 as input (DIR=0); SELx left as GPIO so ADCPCTL owns analog.
     */
    P1DIR &= (uint8_t)~BIT0;
    P1SEL0 &= (uint8_t)~BIT0;
    P1SEL1 &= (uint8_t)~BIT0;
    SYSCFG2 |= ADCPCTL0;

    /*
     * eUSCI_A1 UART: P2SEL = 01 → UCA1RXD on P2.5, UCA1TXD on P2.6.
     * Datasheet Table 6-10 / port diagrams (SLASE59).
     */
    P2SEL0 |= BIT5 | BIT6;
    P2SEL1 &= (uint8_t)~(BIT5 | BIT6);
}

static void adc_init(void)
{
    /* 10-bit ADC, MODOSC, sample-and-hold from ADCSC, channel A0, AVCC/AVSS. */
    ADCCTL0 &= ~ADCENC;
    ADCCTL0 = ADCSHT_2 | ADCON;               /* 16 ADCCLK sample, ADC on */
    ADCCTL1 = ADCSHP;                         /* pulse sample mode */
    ADCCTL2 = ADCRES_1;                       /* 10-bit resolution */
    ADCMCTL0 = ADCINCH_0 | ADCSREF_0;         /* A0, VREF+ = AVCC */
}

static void uart_init_uca1(void)
{
    UCA1CTLW0 = UCSWRST;
    UCA1CTLW0 |= UCSSEL__SMCLK;               /* BRCLK = SMCLK (8 MHz) */
    /* 8N1: UC7BIT/UCSPB/UCPEN remain cleared */
    UCA1BRW = UART_UCBRW;
    UCA1MCTLW = UART_UCMCTLW;
    UCA1CTLW0 &= (uint16_t)~UCSWRST;
    /* RX/TX IRQs left off until application code enables them */
}

void board_led_green(uint8_t on)
{
    if (on != 0U) {
        P1OUT |= LED_GREEN_BIT;
    } else {
        P1OUT &= (uint8_t)~LED_GREEN_BIT;
    }
}

void board_led_red(uint8_t on)
{
    if (on != 0U) {
        P1OUT |= LED_RED_BIT;
    } else {
        P1OUT &= (uint8_t)~LED_RED_BIT;
    }
}

uint16_t board_adc_read_a0(void)
{
    ADCCTL0 |= ADCENC | ADCSC;
    while ((ADCIFG & ADCIFG0) == 0) {
    }
    ADCIFG &= ~ADCIFG0;
    return ADCMEM0;
}

void board_uart_write(const uint8_t *data, uint16_t len)
{
    uint16_t i;

    if ((data == 0) || (len == 0U)) {
        return;
    }

    for (i = 0U; i < len; i++) {
        while ((UCA1IFG & UCTXIFG) == 0) {
        }
        UCA1TXBUF = data[i];
    }

    /* Wait until the shift register is empty so the last stop bit is out. */
    while ((UCA1STATW & UCBUSY) != 0) {
    }
}

void board_init(void)
{
    WDTCTL = WDTPW | WDTHOLD;

    clock_init_8mhz();
    gpio_init();
    adc_init();
    uart_init_uca1();

    /* Apply all port settings that were staged while GPIO was locked. */
    PM5CTL0 &= ~LOCKLPM5;
}
