#include "meshcore_frame.h"

#include <string.h>

static const TransportFrameLimits kMeshcoreLimits = {MESHCORE_SINGLE_MAX_BYTES, MESHCORE_FRAGMENT_BODY_BYTES,
						      MESHCORE_MAX_FRAGMENTS};

uint8_t meshcoreFragmentCount(size_t payload_len)
{
	return transportFragmentCount(&kMeshcoreLimits, payload_len);
}

size_t meshcoreEncodeSingle(const uint8_t *payload, size_t payload_len, uint8_t *out, size_t out_cap)
{
	return transportEncodeSingle(&kMeshcoreLimits, payload, payload_len, out, out_cap);
}

size_t meshcoreEncodeFragment(const uint8_t *payload, size_t payload_len, const uint8_t id[TRANSPORT_MESSAGE_ID_LEN],
			      uint8_t index, uint8_t count, uint8_t *out, size_t out_cap)
{
	return transportEncodeFragment(&kMeshcoreLimits, payload, payload_len, id, index, count, out, out_cap);
}

size_t meshcoreEncodeChannelDataPacket(uint8_t channel_idx, const uint8_t *frame, size_t frame_len, uint8_t *out,
				       size_t out_cap)
{
	if (!frame || !out || frame_len < 1 || frame_len > MESHCORE_TRANSPORT_MTU) {
		return 0;
	}
	const size_t cmd_len = MESHCORE_CHANNEL_DATA_CMD_HEADER_LEN + frame_len;
	const size_t need = MESHCORE_SERIAL_HEADER_LEN + cmd_len;
	if (out_cap < need) {
		return 0;
	}
	out[0] = MESHCORE_SERIAL_TO_RADIO;
	out[1] = static_cast<uint8_t>(cmd_len & 0xffu);
	out[2] = static_cast<uint8_t>(cmd_len >> 8);
	out[3] = MESHCORE_CMD_SEND_CHANNEL_DATA;
	out[4] = channel_idx;
	out[5] = MESHCORE_PATH_FLOOD;
	out[6] = static_cast<uint8_t>(MESHCORE_DATA_TYPE & 0xffu);
	out[7] = static_cast<uint8_t>(MESHCORE_DATA_TYPE >> 8);
	memcpy(out + 8, frame, frame_len);
	return need;
}

enum : uint8_t { RX_IDLE = 0, RX_LEN_LO, RX_LEN_HI, RX_BODY, RX_SKIP };

void meshcoreRxReset(MeshcoreRxParser *parser)
{
	if (parser) {
		parser->state = RX_IDLE;
		parser->len = 0;
		parser->got = 0;
	}
}

size_t meshcoreRxFeed(MeshcoreRxParser *parser, uint8_t byte)
{
	if (!parser) {
		return 0;
	}
	switch (parser->state) {
	case RX_IDLE:
		if (byte == MESHCORE_SERIAL_FROM_RADIO) {
			parser->state = RX_LEN_LO;
		}
		return 0;
	case RX_LEN_LO:
		parser->len = byte;
		parser->state = RX_LEN_HI;
		return 0;
	case RX_LEN_HI:
		parser->len |= static_cast<uint16_t>(byte) << 8;
		parser->got = 0;
		if (parser->len == 0) {
			parser->state = RX_IDLE;
		} else {
			parser->state = parser->len > MESHCORE_RX_FRAME_MAX ? RX_SKIP : RX_BODY;
		}
		return 0;
	case RX_BODY:
		parser->buf[parser->got++] = byte;
		if (parser->got >= parser->len) {
			parser->state = RX_IDLE;
			return parser->len;
		}
		return 0;
	case RX_SKIP:
		if (++parser->got >= parser->len) {
			parser->state = RX_IDLE;
		}
		return 0;
	default:
		meshcoreRxReset(parser);
		return 0;
	}
}

MeshcoreReply meshcoreClassifyReply(const uint8_t *frame, size_t len, uint8_t *err_code)
{
	if (!frame || len == 0) {
		return MESHCORE_REPLY_OTHER;
	}
	if (frame[0] == MESHCORE_RESP_CODE_OK) {
		return MESHCORE_REPLY_OK;
	}
	if (frame[0] == MESHCORE_RESP_CODE_ERR) {
		if (err_code) {
			*err_code = len >= 2 ? frame[1] : 0;
		}
		return MESHCORE_REPLY_ERR;
	}
	return MESHCORE_REPLY_OTHER;
}
