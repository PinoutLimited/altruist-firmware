#pragma once

#include <stdint.h>

/**
 * https is the default way to ingest. The site's certificate authority can change without notice,
 * and some networks block TLS. Devices that are not accepted as JSON would then leave the map, so
 * the reading goes over plain http instead. The envelope is signed, http does not weaken that.
 *
 * After http has worked where https has not, http stays in use for an hour: a blocked handshake
 * takes up to 15 seconds and would otherwise hold the device on every send.
 *
 * For readings only. Anyone who can break TLS can force http, so firmware updates (#248) and
 * /provision must never fall back like this.
 */
class ProtoHttpsFallback {
public:
	static constexpr uint32_t kHttpMs = 60UL * 60UL * 1000UL;

	bool useHttp(uint32_t now_ms)
	{
		// Unsigned difference survives the millis() wrap after 49 days.
		if (active_ && (now_ms - since_ms_) >= kHttpMs)
		{
			active_ = false;
		}
		return active_;
	}

	/**
	 * Call after every send over http. Only 2xx and 403 come from ingest itself. Any other code can
	 * come from the proxy in front of it, for example when its daily limit is used up, and then the
	 * next send goes over https. A good answer does not extend the hour, or https would never return.
	 */
	void onHttpAnswer(int http_code, uint32_t now_ms)
	{
		const bool from_ingest = (http_code >= 200 && http_code < 300) || http_code == 403;
		if (from_ingest && !active_)
		{
			since_ms_ = now_ms;
		}
		active_ = from_ingest;
	}

private:
	bool active_ = false;
	uint32_t since_ms_ = 0;
};
