#include "proto_refusal_pause.h"

#include <stdio.h>

static int g_failed = 0;

static void expect(bool ok, const char *name)
{
	printf("%s  %s\n", ok ? "ok" : "FAIL", name);
	if (!ok) {
		g_failed = 1;
	}
}

static const uint32_t HOUR = ProtoRefusalPause::kPauseMs;

static ProtoRefusalPause refusedAt(uint32_t t)
{
	ProtoRefusalPause p;
	p.onResponse(403, t - 60000);
	p.onResponse(403, t - 30000);
	p.onResponse(403, t);
	return p;
}

/** Requests a refused device makes in a day at the default 30 s interval. */
static int postsPerDay()
{
	ProtoRefusalPause p;
	int posts = 0;
	for (uint32_t t = 0; t < 24 * HOUR; t += 30000) {
		if (p.isPaused(t)) {
			continue;
		}
		posts++;
		p.onResponse(403, t);
	}
	return posts;
}

int main(void)
{
	ProtoRefusalPause fresh;
	expect(!fresh.isPaused(0), "fresh device sends");

	ProtoRefusalPause two;
	two.onResponse(403, 1000);
	two.onResponse(403, 31000);
	expect(!two.isPaused(61000), "two refusals do not pause");

	ProtoRefusalPause p = refusedAt(100000);
	expect(p.isPaused(100001), "three refusals pause");
	expect(p.isPaused(100000 + HOUR - 1), "still paused before the hour ends");
	expect(!p.isPaused(100000 + HOUR), "tries again after an hour");
	p.onResponse(403, 100000 + HOUR);
	expect(p.isPaused(100001 + HOUR), "one refusal after the pause starts the next one");
	p.onResponse(200, 100000 + 2 * HOUR);
	expect(!p.isPaused(100001 + 2 * HOUR), "accepted device stays on protobuf");

	ProtoRefusalPause registered;
	registered.onResponse(200, 1000);
	for (uint32_t t = 31000; t < 10 * 60000; t += 30000) {
		registered.onResponse(403, t);
	}
	expect(!registered.isPaused(10 * 60000), "a device accepted since power-on is never paused");

	ProtoRefusalPause mixed;
	mixed.onResponse(403, 1000);
	mixed.onResponse(403, 2000);
	mixed.onResponse(-1, 3000);
	mixed.onResponse(429, 4000);
	mixed.onResponse(503, 5000);
	expect(!mixed.isPaused(6000), "timeouts, 429 and 5xx do not count");

	ProtoRefusalPause wrap = refusedAt(0xFFFFFF00u);
	expect(wrap.isPaused(0x00000100u), "paused across the millis() wrap");
	expect(!wrap.isPaused(0xFFFFFF00u + HOUR), "ends on time across the wrap");

	const int posts = postsPerDay();
	printf("posts per day when refused: %d (was 2880)\n", posts);
	expect(posts <= 27, "a refused device makes at most 27 requests a day");
	return g_failed;
}
