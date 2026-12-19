#include "wifi_manager.h"

#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WiFi.h>

#include "event_log.h"
#include "kit_config.h"
#include "store.h"
#include "wifi_rules.h"

namespace wifi_manager {

namespace {

DNSServer dns;
Mode gMode = Connecting;
bool gApUp = false;
bool gMdnsUp = false;
uint32_t gConnectStarted = 0;
uint32_t gLostSince = 0;
String gApName;
String gHost;

const uint32_t kConnectMillis = 20000;
const uint32_t kFallbackMillis = 120000;
const uint32_t kRoamCheckMillis = 60000;  // how often a device with a weak signal looks for a better access point of the same network
const int kRoamWeakRssi = -65;            // dBm: a signal at or above this is good enough, no search
const int kRoamBetterBy = 8;              // dB: another access point must be this much stronger (a switch interrupts the music for a second or two)
const uint32_t kPinnedLostMillis = 15000;
uint32_t gRoamChecked = 0;
bool gPinned = false;  // connected to a chosen access point (its BSSID) after a search

std::string deviceName() {
    if (kit::hooks().deviceName) {
        std::string n = kit::hooks().deviceName();
        if (!n.empty()) return n;
    }
    return kit::config().productName;
}

String makeHostname() { return String(kit::hostNameFrom(deviceName(), kit::config().defaultHostName).c_str()); }

void startAccessPoint() {
    if (gApUp) return;
    uint8_t m[6];
    WiFi.macAddress(m);
    gApName = kit::accessPointName(kit::config().accessPointPrefix, m[4], m[5]).c_str();
    WiFi.mode(WIFI_AP_STA);  // the station side stays on: the scan of networks and the reconnect
    WiFi.softAP(gApName.c_str());  // an open network: it only exists for the setup
    delay(100);
    dns.setErrorReplyCode(DNSReplyCode::NoError);
    dns.start(53, "*", WiFi.softAPIP());  // every name leads to the setup page: the captive portal
    gApUp = true;
}

void stopAccessPoint() {
    if (!gApUp) return;
    dns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    gApUp = false;
}

/// A device that is connected with a weak signal looks, now and then, for another access point of the same network that is clearly stronger, and moves to it.
/// A move cuts the connection for a second or two, so it is done only while no music is played.
void roamIfBetter(uint32_t now) {
    if (now - gRoamChecked < kRoamCheckMillis) return;
    gRoamChecked = now;
    if (gApUp || !kit::isWeakSignal(WiFi.RSSI(), kRoamWeakRssi)) return;
    if (kit::hooks().busy && kit::hooks().busy()) return;
    if (WiFi.scanComplete() != WIFI_SCAN_FAILED) return;  // the web page has a scan running or its result is not taken yet
    String ssid = WiFi.SSID();
    int current = WiFi.RSSI();
    int n = WiFi.scanNetworks(false, false, false, 300, 0, ssid.c_str());
    int best = -1000, bestIndex = -1;
    for (int i = 0; i < n; i++) {
        if (WiFi.SSID(i) != ssid) continue;
        if (WiFi.BSSIDstr(i) == WiFi.BSSIDstr()) continue;  // the one we are on
        if (WiFi.RSSI(i) > best) {
            best = WiFi.RSSI(i);
            bestIndex = i;
        }
    }
    if (bestIndex >= 0 && kit::worthMoving(current, best, kRoamBetterBy)) {
        uint8_t* bssid = WiFi.BSSID(bestIndex);
        uint8_t target[6];
        memcpy(target, bssid, 6);
        int channel = WiFi.channel(bestIndex);
        event_log::add("access point %s at %d dBm instead of %d dBm: moving", WiFi.BSSIDstr(bestIndex).c_str(), best, current);
        WiFi.scanDelete();
        store::Wifi w = store::loadWifi();
        WiFi.disconnect();
        WiFi.begin(w.ssid.c_str(), w.password.c_str(), channel, target);
        gPinned = true;
        return;
    }
    WiFi.scanDelete();
}

void startServices() {
    if (!gMdnsUp) {
        gHost = makeHostname();
        if (MDNS.begin(gHost.c_str())) {
            MDNS.addService("http", "tcp", 80);
            gMdnsUp = true;
            if (kit::hooks().onMdnsStarted) kit::hooks().onMdnsStarted();
        }
    }
    if (kit::hooks().onNetworkReady) kit::hooks().onNetworkReady();
}

}  // namespace

void begin() {
    store::Wifi w = store::loadWifi();
    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);
    WiFi.setSleep(false);  // the modem sleep delays packets by up to 100 ms: audio needs a steady flow
    gHost = makeHostname();
    WiFi.setHostname(gHost.c_str());
    if (w.ssid.length() == 0) {
        startAccessPoint();
        gMode = AccessPoint;
        startServices();
        return;
    }
    WiFi.mode(WIFI_STA);
    // several access points with the same name: look at all channels and take the strongest (the default takes the first that answers)
    WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
    WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
    WiFi.begin(w.ssid.c_str(), w.password.c_str());
    gConnectStarted = millis();
    gMode = Connecting;
}

void loop() {
    if (gApUp) dns.processNextRequest();
    bool connected = WiFi.status() == WL_CONNECTED;
    uint32_t now = millis();
    if (gMode == Connecting) {
        if (connected) {
            gMode = Station;
            gLostSince = 0;
            startServices();
        } else if (now - gConnectStarted > kConnectMillis) {
            startAccessPoint();  // the network does not answer: the setup is offered, the connection is still tried
            gMode = AccessPoint;
            startServices();
        }
        return;
    }
    if (gMode == AccessPoint) {
        if (connected && store::loadWifi().ssid.length() > 0) {
            // the network came back (or the first connection succeeded): the setup network is not needed any more
            gLostSince = 0;
            if (now - gConnectStarted > 5000) {
                stopAccessPoint();
                gMode = Station;
                MDNS.end();  // announced on the access point only so far: announce on the network
                gMdnsUp = false;
                startServices();
            }
        }
        return;
    }
    // station
    if (connected) {
        gLostSince = 0;
        roamIfBetter(now);
    } else {
        if (gLostSince == 0) gLostSince = now;
        if (gPinned && now - gLostSince > kPinnedLostMillis) {
            // the access point that was chosen is gone: any access point of the network will do again
            gPinned = false;
            store::Wifi w = store::loadWifi();
            WiFi.disconnect();
            WiFi.begin(w.ssid.c_str(), w.password.c_str());
            event_log::add("the chosen access point is gone: any access point again");
        }
        if (now - gLostSince > kFallbackMillis) {
            startAccessPoint();
            gMode = AccessPoint;
            gConnectStarted = now;
        }
    }
}

Mode mode() { return gMode; }
bool online() { return WiFi.status() == WL_CONNECTED; }
bool accessPointActive() { return gApUp; }
String accessPointName() { return gApName; }
String ssid() { return WiFi.status() == WL_CONNECTED ? WiFi.SSID() : String(""); }
String ip() {
    if (WiFi.status() == WL_CONNECTED) return WiFi.localIP().toString();
    if (gApUp) return WiFi.softAPIP().toString();
    return String("");
}
int rssi() { return WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0; }
String hostname() { return gHost; }
String mac() { return WiFi.macAddress(); }
String bssid() { return WiFi.status() == WL_CONNECTED ? WiFi.BSSIDstr() : String(""); }

int scan(String ssids[], int rssis[], bool secured[], int max) {
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_FAILED) {
        WiFi.scanNetworks(true);
        return -1;
    }
    if (n == WIFI_SCAN_RUNNING) return -1;
    int count = n < max ? n : max;
    for (int i = 0; i < count; i++) {
        ssids[i] = WiFi.SSID(i);
        rssis[i] = WiFi.RSSI(i);
        secured[i] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    }
    WiFi.scanDelete();
    return count;
}

}  // namespace wifi_manager
