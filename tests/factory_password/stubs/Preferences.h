#pragma once
#include "Arduino.h"
#include <map>
struct FakeNvs {
	std::map<std::string, std::string> keys;
	bool full = false;
	int writes = 0;
};
extern FakeNvs nvs;
class Preferences {
	std::string ns;
public:
	bool begin(const char* name, bool) { ns = std::string(name) + "/"; return true; }
	void end() {}
	bool isKey(const char* key) { return nvs.keys.count(ns + key) != 0; }
	size_t getString(const char* key, char* out, size_t size) {
		const std::string& value = nvs.keys[ns + key];
		if (value.size() + 1 > size) return 0;
		strcpy(out, value.c_str());
		return value.size() + 1;
	}
	size_t putString(const char* key, const char* value) {
		if (nvs.full) return 0;
		nvs.writes++;
		nvs.keys[ns + key] = value;
		return strlen(value);
	}
};
