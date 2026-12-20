#include "store.h"

#include <Preferences.h>
#include "kit_config.h"

namespace store {

Wifi loadWifi() {
    Preferences p;
    Wifi w;
    if (!p.begin(kit::config().storeNamespace, true)) return w;
    w.ssid = p.getString("ssid", "");
    w.password = p.getString("pass", "");
    p.end();
    return w;
}

void saveWifi(const String& ssid, const String& password) {
    Preferences p;
    if (!p.begin(kit::config().storeNamespace, false)) return;
    p.putString("ssid", ssid);
    p.putString("pass", password);
    p.end();
}

bool getBytes(const char* key, uint8_t* out, size_t len) {
    Preferences p;
    if (!p.begin(kit::config().storeNamespace, true)) return false;
    bool ok = p.getBytesLength(key) == len;
    if (ok) p.getBytes(key, out, len);
    p.end();
    return ok;
}

void putBytes(const char* key, const uint8_t* data, size_t len) {
    Preferences p;
    if (!p.begin(kit::config().storeNamespace, false)) return;
    p.putBytes(key, data, len);
    p.end();
}

void remove(const char* key) {
    Preferences p;
    if (!p.begin(kit::config().storeNamespace, false)) return;
    p.remove(key);
    p.end();
}

String getString(const char* key, const char* fallback) {
    Preferences p;
    if (!p.begin(kit::config().storeNamespace, true)) return String(fallback);
    String text = p.getString(key, fallback);
    p.end();
    return text;
}

void putString(const char* key, const String& value) {
    Preferences p;
    if (!p.begin(kit::config().storeNamespace, false)) return;
    p.putString(key, value);
    p.end();
}

void factoryReset() {
    Preferences p;
    if (!p.begin(kit::config().storeNamespace, false)) return;
    p.remove("ssid");
    p.remove("pass");
    const char* const* keys = kit::config().resetKeys;
    for (int i = 0; keys != nullptr && keys[i] != nullptr; i++) p.remove(keys[i]);
    p.end();
}

}  // namespace store
