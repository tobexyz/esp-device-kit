// What the device keeps in its flash (NVS): the Wi-Fi network, the key of the device and, for the product, strings under keys of its own.
#pragma once
#include <Arduino.h>

namespace store {

struct Wifi {
    String ssid;
    String password;
};
Wifi loadWifi();
void saveWifi(const String& ssid, const String& password);

/// The static key of the device (its identity for the protocol): made from the hardware random number generator on the first start.
void loadIdentity(uint8_t privateKey[32], uint8_t publicKey[32]);

/// A string of the product (its settings, for example) under a key; {@code fallback} when there is none.
String getString(const char* key, const char* fallback = "");
void putString(const char* key, const String& value);

/// Erases the Wi-Fi network and the keys of {@code kit::Config::resetKeys} (the identity stays: it is not a setting).
void factoryReset();

}  // namespace store
