#include "proto_https_fallback.h"

#include <stdio.h>

static int g_failed = 0;

static void expect(bool ok, const char *name)
{
	printf("%s  %s\n", ok ? "ok" : "FAIL", name);
	if (!ok) {
		g_failed = 1;
	}
}

int main(void)
{
	const uint32_t HOUR = ProtoHttpsFallback::kHttpMs;

	ProtoHttpsFallback f;
	expect(!f.useHttp(0), "starts with https");

	const int no_answer[] = {-1, 429, 503};
	for (int code : no_answer) {
		f.onHttpAnswer(code, 1000);
		expect(!f.useHttp(2000), "no answer from ingest: https on the next send");
	}

	f.onHttpAnswer(200, 1000);
	expect(f.useHttp(1000 + HOUR - 1), "http worked: stays on http for an hour");
	f.onHttpAnswer(200, 1000 + HOUR + 5000);
	expect(!f.useHttp(1000 + HOUR + 30000), "a good answer does not extend the hour");

	f.onHttpAnswer(403, 5000);
	expect(f.useHttp(6000), "403 comes from ingest itself: stays on http");

	// The proxy limit runs out five minutes into the http hour while https works again.
	ProtoHttpsFallback g;
	g.onHttpAnswer(200, 0);
	int refused = 0;
	for (uint32_t t = 30000; t < HOUR; t += 30000) {
		if (!g.useHttp(t)) {
			continue;
		}
		const int code = t < 5 * 60000 ? 200 : 429;
		refused += code != 200;
		g.onHttpAnswer(code, t);
	}
	expect(refused == 1, "limit used up during the hour: one refusal, then https");

	ProtoHttpsFallback w;
	w.onHttpAnswer(200, 0xFFFFFF00u);
	expect(w.useHttp(0x100u), "holds across the millis() wrap");
	expect(!w.useHttp(0xFFFFFF00u + HOUR), "ends on time across the wrap");
	return g_failed;
}
