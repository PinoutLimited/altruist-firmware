#include "config_manager/config_defaults.h"
#include "config_manager/factory_password.h"
#include "improv/improv_serial.h"
#include <Preferences.h>
#include <WiFi.h>

#include <cstdio>
#include <cstdlib>

FakeSerial Serial;
FakeWiFi WiFi;
FakeNvs nvs;
namespace cfg {
	char fs_pwd[LEN_CFG_PASSWORD];
	char www_password[LEN_CFG_PASSWORD];
}
static bool restart_requested = false;
unsigned long millis() { return 0; }
void delay(unsigned long) {}
void debugSetUsbQuiet(bool) {}
void wifiRequestImprovProvisionRestart() { restart_requested = true; }

#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static const std::string LABEL = "k4mw8qz2hp";
static const std::string ERROR_INVALID = std::string("IMPROV\x01\x02\x01\x01", 10);
static const std::string ERROR_UNKNOWN = std::string("IMPROV\x01\x02\x01\xff", 10);

static std::string frame(uint8_t type, const std::string& data) {
	std::string f = "IMPROV\x01";
	f += (char)type;
	f += (char)data.size();
	f += data;
	uint8_t sum = 0;
	for (unsigned char c : f) sum += c;
	return f + (char)sum;
}

static std::string command(uint8_t cmd, const std::string& text) {
	std::string d(1, (char)cmd);
	d += (char)(text.size() + 1);
	d += (char)text.size();
	return frame(3, d + text);
}

static std::string send(const std::string& bytes) {
	Serial.out.clear();
	restart_requested = false;
	Serial.in = bytes;
	improv_serial_loop();
	return Serial.out;
}

static bool has(const std::string& out, const std::string& part) { return out.find(part) != std::string::npos; }

/** What a reset or a new config leaves in memory before init_config() runs. */
static void boot(const char* saved_ap = FS_PWD, const char* saved_web = "") {
	strcpy(cfg::fs_pwd, saved_ap);
	strcpy(cfg::www_password, saved_web);
	factoryPasswordLoad();
	cfgApplyFactoryPassword();
	improv_serial_setup();
}

int main() {
	// A device without a label keeps the built-in hotspot password and asks for its own.
	boot();
	CHECK(std::string(factoryPassword()).empty());
	CHECK(std::string(cfg::fs_pwd) == FS_PWD);
	CHECK(std::string(cfg::www_password).empty());

	// Writing: the reply carries what was stored, then the device restarts.
	const std::string reply = frame(4, std::string("\x81\x0b\x0a", 3) + LABEL);
	CHECK(has(send(command(0x81, LABEL)), reply));
	CHECK(restart_requested);
	CHECK(nvs.writes == 1);

	// After any reset the label password opens both the hotspot and the page.
	boot();
	CHECK(cfg::fs_pwd == LABEL);
	CHECK(cfg::www_password == LABEL);

	// The same command again confirms it: no write, no restart.
	CHECK(has(send(command(0x81, LABEL)), reply));
	CHECK(!restart_requested);
	CHECK(nvs.writes == 1);

	// Passwords the owner chose stay.
	boot("my own hotspot", "my own page");
	CHECK(std::string(cfg::fs_pwd) == "my own hotspot");
	CHECK(std::string(cfg::www_password) == "my own page");

	// Refused, and the stored password does not change.
	for (const std::string& bad : {std::string("short12"), std::string(64, 'a'), std::string("with space"),
	                               std::string("semi;colon"), std::string(FS_PWD), std::string()}) {
		CHECK(has(send(command(0x81, bad)), ERROR_INVALID));
		CHECK(!restart_requested);
		CHECK(factoryPassword() == LABEL);
	}
	CHECK(has(send(frame(3, "\x81")), ERROR_INVALID));
	CHECK(has(send(frame(3, std::string("\x81\x05\x09" "abcd", 7))), ERROR_INVALID));

	// A failed write is an error, not a silent success.
	nvs.full = true;
	CHECK(has(send(command(0x81, "anotherone9")), ERROR_UNKNOWN));
	CHECK(!restart_requested);
	nvs.full = false;

	// The longest accepted password fits everywhere.
	const std::string longest(63, 'z');
	CHECK(has(send(command(0x81, longest)), longest));
	boot();
	CHECK(cfg::fs_pwd == longest);

	// A damaged record counts as no label.
	nvs.keys["factory/label_pwd"] = "bad value";
	boot();
	CHECK(std::string(cfg::fs_pwd) == FS_PWD);

	// The owner command shares the parser.
	String owner;
	improv_set_rws_owner_callback([&](const String& o) { owner = o; });
	CHECK(has(send(command(0x80, "4Owner")), frame(4, std::string("\x80\x00", 2))));
	CHECK(owner == "4Owner");

	// A frame longer than the buffer is dropped, and the next one still works.
	send(frame(3, std::string(255, 'x')));
	CHECK(has(send(command(0x80, "4Next")), frame(4, std::string("\x80\x00", 2))));

	puts("factory password: ok");
}
