#include "thyone.h"

#include "board.h"

#include <stddef.h>

#define THYONE_STX 0x02U

/* STX + CMD + LEN(2) + 16 payload + CS */
#define THYONE_U16X8_FRAME_LEN (1U + 1U + 2U + THYONE_U16_PAYLOAD_BYTES + 1U)

static uint8_t thyone_checksum(const uint8_t *bytes, uint16_t len)
{
    uint8_t cs = 0U;
    uint16_t i;

    for (i = 0U; i < len; i++) {
        cs ^= bytes[i];
    }
    return cs;
}

static int thyone_build_u16x8_frame(uint8_t cmd,
                                    const uint16_t values[THYONE_U16_COUNT],
                                    uint8_t *frame)
{
    uint16_t i;
    uint16_t off;

    if ((values == NULL) || (frame == NULL)) {
        return -1;
    }

    if ((cmd != THYONE_CMD_BROADCAST_DATA_REQ)
        && (cmd != THYONE_CMD_UNICAST_DATA_REQ)
        && (cmd != THYONE_CMD_MULTICAST_DATA_REQ)) {
        return -1;
    }

    frame[0] = THYONE_STX;
    frame[1] = cmd;
    frame[2] = (uint8_t)(THYONE_U16_PAYLOAD_BYTES & 0xFFU);        /* length LSB */
    frame[3] = (uint8_t)((THYONE_U16_PAYLOAD_BYTES >> 8) & 0xFFU); /* length MSB */

    off = 4U;
    for (i = 0U; i < THYONE_U16_COUNT; i++) {
        frame[off++] = (uint8_t)(values[i] & 0xFFU);        /* LE low */
        frame[off++] = (uint8_t)((values[i] >> 8) & 0xFFU); /* LE high */
    }

    frame[off] = thyone_checksum(frame, off);
    return 0;
}

int thyone_send_u16x8_cmd(uint8_t cmd, const uint16_t values[THYONE_U16_COUNT])
{
    uint8_t frame[THYONE_U16X8_FRAME_LEN];

    if (thyone_build_u16x8_frame(cmd, values, frame) != 0) {
        return -1;
    }

    board_uart_write(frame, (uint16_t)sizeof(frame));
    return 0;
}

int thyone_send_u16x8(const uint16_t values[THYONE_U16_COUNT])
{
    return thyone_send_u16x8_cmd(THYONE_CMD_BROADCAST_DATA_REQ, values);
}
