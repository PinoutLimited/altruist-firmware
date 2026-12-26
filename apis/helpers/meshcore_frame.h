#ifndef ALTRUIST_MESHCORE_FRAME_H
#define ALTRUIST_MESHCORE_FRAME_H

/*
 * Connectivity Protocol MeshCore Transport v1 (sender).
 * Spec: connectivity-protocol/transport/meshcore/v1.md
 * Frames travel as MeshCore group channel datagrams via the companion radio command
 * CMD_SEND_CHANNEL_DATA, data_type 0xFF52, flood routing.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "transport_frame.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MESHCORE_TRANSPORT_MTU 165u
#define MESHCORE_SINGLE_MAX_BYTES 164u
#define MESHCORE_FRAGMENT_BODY_BYTES 157u
#define MESHCORE_MAX_FRAGMENTS 4u
#define MESHCORE_MAX_PAYLOAD_BYTES (MESHCORE_MAX_FRAGMENTS * MESHCORE_FRAGMENT_BODY_BYTES)
#define MESHCORE_DATA_TYPE 0xFF52u
/* Slot 0 is the MeshCore public channel; the private channel secret is set on the radio by USB at provisioning. */
#define MESHCORE_DEFAULT_CHANNEL_IDX 1u

/* Companion radio serial protocol (MeshCore examples/companion_radio). */
#define MESHCORE_CMD_SEND_CHANNEL_DATA 62u
#define MESHCORE_PATH_FLOOD 0xFFu
#define MESHCORE_SERIAL_TO_RADIO '<'
#define MESHCORE_SERIAL_FROM_RADIO '>'
#define MESHCORE_SERIAL_HEADER_LEN 3u
#define MESHCORE_CHANNEL_DATA_CMD_HEADER_LEN 5u
#define MESHCORE_RESP_CODE_OK 0u
#define MESHCORE_RESP_CODE_ERR 1u
#define MESHCORE_RX_FRAME_MAX 176u
#define MESHCORE_CHANNEL_DATA_PACKET_MAX \
	(MESHCORE_SERIAL_HEADER_LEN + MESHCORE_CHANNEL_DATA_CMD_HEADER_LEN + MESHCORE_TRANSPORT_MTU)

/* 0 = too large / empty. 1 = use SINGLE. 2..4 = FRAGMENT count. */
uint8_t meshcoreFragmentCount(size_t payload_len);

size_t meshcoreEncodeSingle(const uint8_t *payload, size_t payload_len, uint8_t *out, size_t out_cap);

size_t meshcoreEncodeFragment(const uint8_t *payload, size_t payload_len, const uint8_t id[TRANSPORT_MESSAGE_ID_LEN],
			      uint8_t index, uint8_t count, uint8_t *out, size_t out_cap);

/* Wraps one transport frame into a serial packet for the companion radio:
 * '<' len16le | CMD_SEND_CHANNEL_DATA channel_idx 0xFF(flood) data_type16le | frame */
size_t meshcoreEncodeChannelDataPacket(uint8_t channel_idx, const uint8_t *frame, size_t frame_len, uint8_t *out,
				       size_t out_cap);

/* Radio -> host serial frames: '>' len16le | frame. */
typedef struct {
	uint8_t state;
	uint16_t len;
	uint16_t got;
	uint8_t buf[MESHCORE_RX_FRAME_MAX];
} MeshcoreRxParser;

void meshcoreRxReset(MeshcoreRxParser *parser);

/* Feeds one byte. Returns the frame length when a whole frame is in parser->buf, else 0.
 * Frames longer than MESHCORE_RX_FRAME_MAX are skipped. */
size_t meshcoreRxFeed(MeshcoreRxParser *parser, uint8_t byte);

typedef enum { MESHCORE_REPLY_OTHER = 0, MESHCORE_REPLY_OK, MESHCORE_REPLY_ERR } MeshcoreReply;

/* Classifies a radio frame; *err_code gets the companion ERR_CODE_* for MESHCORE_REPLY_ERR. */
MeshcoreReply meshcoreClassifyReply(const uint8_t *frame, size_t len, uint8_t *err_code);

#ifdef __cplusplus
}
#endif

#endif
