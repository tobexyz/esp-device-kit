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

/// Bytes of the product (a key, for example) under a key. @return false if there are none of that length
bool getBytes(const char* key, uint8_t* out, size_t len);
void putBytes(const char* key, const uint8_t* data, size_t len);
/// Removes a key of the product.
void remove(const char* key);

/// A string of the product (its settings, for example) under a key; {@code fallback} when there is none.
String getString(const char* key, const char* fallback = "");
void putString(const char* key, const String& value);

/// Erases the Wi-Fi network and the keys of {@code kit::Config::resetKeys} (what a product keeps under other keys stays: its identity, for example).
void factoryReset();

}  // namespace store
