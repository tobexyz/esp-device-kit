#include "store.h"

#include <Preferences.h>
#include <esp_system.h>

#include "curve25519.h"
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

void loadIdentity(uint8_t priv[32], uint8_t pub[32]) {
    Preferences p;
    p.begin(kit::config().storeNamespace, false);
    if (p.getBytesLength("idkey") == 32) {
        p.getBytes("idkey", priv, 32);
    } else {
        esp_fill_random(priv, 32);
        p.putBytes("idkey", priv, 32);
    }
    p.end();
    sp::x25519Base(pub, priv);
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
    p.remove("pairrec");  // the pairing records go with a factory reset; the identity and the pairing PSK are provisioned and stay
    const char* const* keys = kit::config().resetKeys;
    for (int i = 0; keys != nullptr && keys[i] != nullptr; i++) p.remove(keys[i]);
    p.end();
}

}  // namespace store
