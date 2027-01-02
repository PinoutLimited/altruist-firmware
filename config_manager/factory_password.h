#ifndef FACTORY_PASSWORD_H
#define FACTORY_PASSWORD_H

/**
 * Password printed on the label of this device, written over USB at assembly.
 * It lives in NVS, not in config.json: a factory reset deletes the config, and the label must still be right.
 */

/** Reads the password from NVS. Call once at boot, before the config is applied. */
void factoryPasswordLoad();

/** Empty string on a device without a label password. */
const char* factoryPassword();

/** 8–63 Latin letters and digits, and not the built-in password. */
bool factoryPasswordValid(const char* password);

/** Writes to NVS and reads back; false if the password is not valid or was not stored. */
bool factoryPasswordSave(const char* password);

/** Puts the label password wherever the owner has not chosen one: setup hotspot and Web UI. */
void cfgApplyFactoryPassword();

#endif
