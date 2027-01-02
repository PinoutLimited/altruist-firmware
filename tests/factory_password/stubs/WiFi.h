#pragma once
#include "Arduino.h"
#define WIFI_AUTH_OPEN 0
struct FakeIp { String toString() const { return "192.0.2.1"; } };
struct FakeWiFi {
	int scanNetworks(bool, bool) { return 0; }
	void scanDelete() {}
	String SSID(int) { return ""; }
	int RSSI(int) { return 0; }
	int encryptionType(int) { return 0; }
	FakeIp localIP() { return {}; }
};
extern FakeWiFi WiFi;
