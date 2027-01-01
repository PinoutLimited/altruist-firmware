#pragma once

#include <stdint.h>

/**
 * https is the default way to ingest. The site's certificate authority can change without notice,
 * and some networks block TLS. Devices that are not accepted as JSON would then leave the map, so
 * the reading goes over plain http instead. The envelope is signed, http does not weaken that.
 *
 * After http has worked where https has not, http stays in use for an hour: a blocked handshake
 * takes up to 15 seconds and would otherwise hold the device on every send.
 */
class ProtoHttpsFallback {
public:
	static constexpr uint32_t kHttpMs = 60UL * 60UL * 1000UL;

	bool useHttp(uint32_t now_ms) const
	{
		// Unsigned difference survives the millis() wrap after 49 days.
		return active_ && (now_ms - since_ms_) < kHttpMs;
	}

	/** Any HTTP status counts as an answer. No answer at all means the network is down, not https. */
	void onHttpAfterHttpsFailed(int http_code, uint32_t now_ms)
	{
		active_ = http_code > 0;
		since_ms_ = now_ms;
	}

private:
	bool active_ = false;
	uint32_t since_ms_ = 0;
};
