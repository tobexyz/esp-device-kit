// What differs between the products that use the kit (the names) and what a product adds (hooks). A product calls kit::begin() first in setup(), before anything else of the kit.
#pragma once
#include <cstdint>
#include <functional>
#include <string>

namespace kit {

/// The strings must live as long as the firmware (string literals).
struct Config {
    const char* productName = "ESP Device";      // the realm of the web password, the default title
    const char* defaultHostName = "esp-device";  // the host name when the device name gives none
    const char* accessPointPrefix = "Device";    // the setup network is "<prefix>-ABCD"
    const char* storeNamespace = "device";       // the NVS namespace (keep it when a product moves to the kit: the stored settings, network and key stay)
    const char* const* resetKeys = nullptr;      // keys of the product in that namespace that a factory reset erases (null terminated list); the kit's own are always erased
};

struct Hooks {
    std::function<std::string()> deviceName;  // the name the user gave (empty: the product name)
    std::function<std::string()> webPassword;  // the password of the web UI (user "admin"); empty: open
    std::function<void()> resetSettings;      // the factory reset: the product forgets its settings (the kit erases the network and the keys of Config::resetKeys)
    std::function<bool()> busy;               // a stream runs: no search for a better access point (a move cuts the connection)
    std::function<void()> onMdnsStarted;      // mDNS is up (the kit has added the web server): the product adds its services
    std::function<void(uint32_t)> buttonReleased;  // the BOOT button was released after being held for that many milliseconds (not called when the hold ended in the factory reset)
    std::function<void()> onNetworkReady;     // the device is on a network or on its setup network: the product starts its servers (called again when it changes)
};

void begin(const Config& config, const Hooks& hooks);
const Config& config();
const Hooks& hooks();

}  // namespace kit
