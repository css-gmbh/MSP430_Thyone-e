#ifndef THYONE_H
#define THYONE_H

#include <stdint.h>

/*
 * Würth Elektronik Thyone-e (article 2612011021000) host UART driver.
 *
 * Command-mode framing per UM_Thyone-e_2612011021000 (rev1.0) §7.2:
 *   STX (0x02) | CMD (1) | LENGTH (2, little-endian) | PAYLOAD (N) | CS (1)
 * CS = byte-wise XOR of all preceding bytes including STX.
 *
 * UART: eUSCI_A1 @ 115200 8N1 (board_init), P2.5 RX / P2.6 TX.
 * This module only builds and transmits request frames; CNF / IND parsing
 * is left to a later receive path.
 */

/* UM §7.3 user-data request commands */
#define THYONE_CMD_UNICAST_DATA_REQ   0x04U
#define THYONE_CMD_MULTICAST_DATA_REQ 0x05U
#define THYONE_CMD_BROADCAST_DATA_REQ 0x06U

#define THYONE_U16_COUNT 8U
#define THYONE_U16_PAYLOAD_BYTES (THYONE_U16_COUNT * 2U)

/*
 * Transmit 8 uint16 values as radio user data.
 *
 * Packs values little-endian into a 16-byte payload and sends
 * CMD_BROADCAST_DATA_REQ (0x06) so no destination address setup is required.
 * Blocking on UCA1 until the UART frame is fully shifted out.
 *
 * Returns 0 on success, -1 if values is NULL.
 * Does not wait for CMD_DATA_CNF / CMD_TXCOMPLETE_RSP.
 */
int thyone_send_u16x8(const uint16_t values[THYONE_U16_COUNT]);

/*
 * Same payload as thyone_send_u16x8(), but with an explicit data request CMD:
 *   THYONE_CMD_BROADCAST_DATA_REQ (0x06)
 *   THYONE_CMD_UNICAST_DATA_REQ   (0x04) — uses module MAC_DEST_ADDRESS
 *   THYONE_CMD_MULTICAST_DATA_REQ (0x05) — uses module MAC_GROUP_ID
 *
 * Returns 0 on success, -1 if values is NULL or cmd is unsupported.
 */
int thyone_send_u16x8_cmd(uint8_t cmd, const uint16_t values[THYONE_U16_COUNT]);

#endif
