#include "wifi_qr.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

static std::string text(const std::string& ssid, const std::string& password) {
	char out[WIFI_QR_TEXT_SIZE];
	const size_t len = wifiQrText(ssid.c_str(), password.c_str(), out, sizeof(out));
	assert(len == strlen(out));
	return out;
}

int main() {
	// The name every Insight has since R_2026-06.01, with the built-in password: 57 bytes, version 3 holds 53.
	const std::string insight = text("Altruist-insight-206EF108F25C", "123456789");
	assert(insight == "WIFI:S:Altruist-insight-206EF108F25C;T:WPA2;P:123456789;;");
	assert(wifiQrVersion(insight.size()) == 4);

	assert(wifiQrVersion(53) == 3);
	assert(wifiQrVersion(54) == 4);
	assert(wifiQrVersion(230) == 9);
	assert(wifiQrVersion(231) == 0);

	assert(text("a;b", "p\\w:\",1") == "WIFI:S:a\\;b;T:WPA2;P:p\\\\w\\:\\\"\\,1;;");

	// The longest name and password the settings page accepts, every byte escaped.
	const std::string longest = text(std::string(32, ';'), std::string(63, ';'));
	assert(longest.size() == WIFI_QR_TEXT_SIZE - 1);
	assert(wifiQrVersion(longest.size()) != 0);

	char small[20];
	assert(wifiQrText("Altruist", "123456789", small, sizeof(small)) == 0);

	puts("wifi qr: ok");
}
