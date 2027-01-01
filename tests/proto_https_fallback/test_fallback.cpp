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

	f.onHttpAfterHttpsFailed(-1, 1000);
	expect(!f.useHttp(2000), "network down: https is tried again next time");

	f.onHttpAfterHttpsFailed(200, 1000);
	expect(f.useHttp(1000 + HOUR - 1), "http worked: stays on http for an hour");
	expect(!f.useHttp(1000 + HOUR), "https is tried again after an hour");

	f.onHttpAfterHttpsFailed(403, 5000);
	expect(f.useHttp(6000), "403 comes from ingest itself: stays on http");

	f.onHttpAfterHttpsFailed(429, 5000);
	expect(!f.useHttp(6000), "proxy limit used up: https is tried again next time");
	f.onHttpAfterHttpsFailed(503, 5000);
	expect(!f.useHttp(6000), "proxy error: https is tried again next time");

	f.onHttpAfterHttpsFailed(200, 0xFFFFFF00u);
	expect(f.useHttp(0x100u), "holds across the millis() wrap");
	expect(!f.useHttp(0xFFFFFF00u + HOUR), "ends on time across the wrap");
	return g_failed;
}
