#include "factory_password.h"
#include <Arduino.h>
#include "config_defaults.h"
#include "../defines.h"
#include <Preferences.h>
#include <ctype.h>
#include <string.h>

static const char NVS_NAMESPACE[] = "factory";
static const char NVS_KEY[] = "label_pwd";

static char s_password[SETUP_AP_PASSWORD_MAX_LEN + 1] = "";

void factoryPasswordLoad() {
	char stored[sizeof(s_password)] = "";
	Preferences prefs;
	if (prefs.begin(NVS_NAMESPACE, true)) {
		if (prefs.isKey(NVS_KEY)) {
			prefs.getString(NVS_KEY, stored, sizeof(stored));
		}
		prefs.end();
	}
	strcpy(s_password, factoryPasswordValid(stored) ? stored : "");
}

const char* factoryPassword() {
	return s_password;
}

bool factoryPasswordValid(const char* password) {
	const size_t len = strlen(password);
	if (len < SETUP_PASSWORD_MIN_LEN || len > SETUP_AP_PASSWORD_MAX_LEN) {
		return false;
	}
	for (size_t i = 0; i < len; i++) {
		if (!isalnum(static_cast<unsigned char>(password[i]))) {
			return false;
		}
	}
	return strcmp(password, FS_PWD) != 0;
}

bool factoryPasswordSave(const char* password) {
	if (!factoryPasswordValid(password)) {
		return false;
	}
	Preferences prefs;
	if (prefs.begin(NVS_NAMESPACE, false)) {
		prefs.putString(NVS_KEY, password);
		prefs.end();
	}
	factoryPasswordLoad();
	return strcmp(s_password, password) == 0;
}

void cfgApplyFactoryPassword() {
	if (s_password[0] == '\0') {
		return;
	}
	if (strcmp(cfg::fs_pwd, FS_PWD) == 0) {
		strcpy(cfg::fs_pwd, s_password);
	}
	if (cfg::www_password[0] == '\0') {
		strcpy(cfg::www_password, s_password);
	}
}
