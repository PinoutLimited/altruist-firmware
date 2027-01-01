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

	/**
	 * Only 2xx and 403 come from ingest itself. Any other code can come from the proxy in front of
	 * it, for example when its daily limit is used up, and then https must be tried again at once.
	 */
	void onHttpAfterHttpsFailed(int http_code, uint32_t now_ms)
	{
		active_ = (http_code >= 200 && http_code < 300) || http_code == 403;
		since_ms_ = now_ms;
	}

private:
	bool active_ = false;
	uint32_t since_ms_ = 0;
};
