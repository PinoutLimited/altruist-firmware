#ifndef WIFI_QR_H
#define WIFI_QR_H

#include <stddef.h>
#include <stdint.h>

/** Longest text: 19 fixed bytes plus a 32-byte name and a 63-byte password, every byte escaped. */
#define WIFI_QR_TEXT_SIZE (19 + 2 * (32 + 63) + 1)

/**
 * Smallest QR version that holds `len` bytes at ECC_LOW, 0 if none of 3..9 does.
 * qrcode_initText() does not check the length: too long a text gives a code no phone can read.
 */
inline uint8_t wifiQrVersion(size_t len) {
	static const uint8_t capacity[] = {53, 78, 106, 134, 154, 192, 230};
	for (uint8_t i = 0; i < sizeof(capacity); i++) {
		if (len <= capacity[i]) {
			return 3 + i;
		}
	}
	return 0;
}

/** WIFI:S:<name>;T:WPA2;P:<password>;; — returns the length, 0 if `out` is too small. */
inline size_t wifiQrText(const char* ssid, const char* password, char* out, size_t out_size) {
	size_t pos = 0;
	bool fits = true;
	auto put = [&](char c) {
		if (pos + 1 < out_size) {
			out[pos++] = c;
		} else {
			fits = false;
		}
	};
	auto raw = [&](const char* s) {
		while (*s) {
			put(*s++);
		}
	};
	// These five characters end a field unless they are escaped.
	auto field = [&](const char* s) {
		for (; *s; s++) {
			if (*s == '\\' || *s == ';' || *s == ',' || *s == ':' || *s == '"') {
				put('\\');
			}
			put(*s);
		}
	};
	raw("WIFI:S:");
	field(ssid);
	raw(";T:WPA2;P:");
	field(password);
	raw(";;");
	out[pos] = '\0';
	return fits ? pos : 0;
}

#endif
