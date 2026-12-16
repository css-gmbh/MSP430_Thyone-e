# MSP430_Thyone-e

Bare-metal firmware for an **MSP430FR2433** host paired with a Würth Elektronik **Thyone-e** radio module (article **2612011021000**).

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
| `src/main.c` | Entry: `board_init()`, green blink, demo `thyone_send_u16x8()` |
| `src/board.c` | Clock, GPIO, ADC, UCA1 init + blocking UART write |
| `src/board.h` | Public board API |
| `src/thyone.c` / `src/thyone.h` | Thyone-e command-mode TX |

## Thyone-e send API

Framing follows UM_Thyone-e_2612011021000 §7.2:

`STX 0x02 | CMD | LENGTH (LE) | PAYLOAD | CS` where `CS` is the XOR of all preceding bytes.

```c
#include "thyone.h"

uint16_t values[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
thyone_send_u16x8(values); /* CMD_BROADCAST_DATA_REQ (0x06) */

/* Or pick the addressing mode explicitly: */
thyone_send_u16x8_cmd(THYONE_CMD_UNICAST_DATA_REQ, values);   /* 0x04 */
thyone_send_u16x8_cmd(THYONE_CMD_MULTICAST_DATA_REQ, values); /* 0x05 */
```

The eight `uint16_t` values are packed **little-endian** into a 16-byte radio payload (within the 224-byte max). The call is blocking on UCA1 TX only; it does not wait for `CMD_DATA_CNF` / `CMD_TXCOMPLETE_RSP`.

## Build

Toolchain: [MSP430-GCC-OPENSOURCE](https://www.ti.com/tool/MSP430-GCC-OPENSOURCE) (`msp430-elf-gcc`) plus matching support files. Verified with GCC **9.3.1.11** and support files **1.212**.

```sh
make
# or, if headers/linker scripts are not installed into the toolchain tree:
make SUPPORT_FILE_DIRECTORY=/path/to/msp430-gcc-support-files/include
```

Output: `build/msp430_thyone_e.elf`.

CCS: create an empty MSP430FR2433 project and add `src/main.c`, `src/board.c`, and `src/thyone.c`.

## Assumptions

- **LED polarity:** active high (pin high → LED on). Invert in `board_led_*` if the board sinks LEDs.
- **UART baud:** 115200 8N1 to match the Thyone-e command interface default.
- **ADC:** single-ended A0 vs AVCC; sample-and-hold 16 ADCCLK cycles.
- **Thyone-e default TX:** `thyone_send_u16x8()` uses broadcast (`0x06`); unicast/multicast need module user settings (`MAC_DEST_ADDRESS` / `MAC_GROUP_ID`).
- **Payload endianness:** little-endian uint16 (same as MSP430 and Würth length fields).
- Unused pins are driven low as outputs to avoid floating inputs.
