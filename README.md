# MSP430_Thyone-e

Bare-metal firmware for an **MSP430FR2433** host paired with a Würth Elektronik **Thyone-e** radio module.

| Item | Value |
| --- | --- |
| MCU | Texas Instruments MSP430FR2433 |
| Clock | MCLK = SMCLK = 8 MHz (DCOCLKDIV / FLL, REFO) |
| UART | eUSCI_A1, **115200 8N1** (Thyone-e default) |
| ADC | 10-bit, channel **A0** on P1.0, AVCC reference |

## Pin map

| Function | Pin | Notes |
| --- | --- | --- |
| Digital in + pull-up | P1.4, P1.7 | Internal pull-up enabled |
| Digital in | P2.7 | No pull-up / pull-down |
| ADC A0 | P1.0 | `SYSCFG2.ADCPCTL0` |
| UCA1 RX | P2.5 | Port function `01` |
| UCA1 TX | P2.6 | Port function `01` |
| Green LED | P1.5 | Active high |
| Red LED | P1.6 | Active high |

## Software

| File | Role |
| --- | --- |
| `src/main.c` | Entry: `board_init()`, brief green blink, LPM0 idle |
| `src/board.c` | Clock, GPIO, ADC, and UCA1 init |
| `src/board.h` | Public board API |

## Build

Toolchain: [MSP430-GCC-OPENSOURCE](https://www.ti.com/tool/MSP430-GCC-OPENSOURCE) (`msp430-elf-gcc`) plus matching support files. Verified with GCC **9.3.1.11** and support files **1.212**.

```sh
make
# or, if headers/linker scripts are not installed into the toolchain tree:
make SUPPORT_FILE_DIRECTORY=/path/to/msp430-gcc-support-files/include
```

Output: `build/msp430_thyone_e.elf`.

CCS: create an empty MSP430FR2433 project and add `src/main.c` and `src/board.c`.

## Assumptions

- **LED polarity:** active high (pin high → LED on). Invert in `board_led_*` if the board sinks LEDs.
- **UART baud:** 115200 8N1 to match the Thyone-e command interface default.
- **ADC:** single-ended A0 vs AVCC; sample-and-hold 16 ADCCLK cycles.
- Unused pins are driven low as outputs to avoid floating inputs.
