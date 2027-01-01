#pragma once

#include <stdint.h>

/**
 * ingest answers 403 to a device that is not registered in CPS. The same reading then goes out
 * as JSON, so the map loses nothing, but every refused POST still counts against the daily
 * request limit in front of ingest. After a few refusals in a row we send JSON only for an hour.
 *
 * Kept in RAM on purpose: a reboot tries protobuf again at once, e.g. right after registration.
 */
class ProtoRefusalPause {
public:
	// Three, not one: a registered device has seen single 403s and should stay on protobuf.
	static constexpr uint8_t kRefusalsBeforePause = 3;
	static constexpr uint32_t kPauseMs = 60UL * 60UL * 1000UL;

	bool isPaused(uint32_t now_ms) const
	{
		// Unsigned difference survives the millis() wrap after 49 days.
		return refusals_ >= kRefusalsBeforePause && (now_ms - last_refusal_ms_) < kPauseMs;
	}

	/** Only 403 counts. Timeouts and 5xx say nothing about registration. */
	void onResponse(int http_code, uint32_t now_ms)
	{
		if (http_code >= 200 && http_code <= 208)
		{
			refusals_ = 0;
			return;
		}
		if (http_code != 403)
		{
			return;
		}
		// The count stays at the threshold, so one more 403 after the pause starts the next one.
		if (refusals_ < kRefusalsBeforePause)
		{
			refusals_++;
		}
		last_refusal_ms_ = now_ms;
	}

private:
	uint8_t refusals_ = 0;
	uint32_t last_refusal_ms_ = 0;
};
