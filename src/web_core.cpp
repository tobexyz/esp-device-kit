#include "web_core.h"

#include <Update.h>
#include <WiFi.h>
#include <esp_system.h>

#include "board.h"
#include "kit_config.h"
#include "pairing.h"
#include "store.h"
#include "wifi_manager.h"

namespace web_core {

namespace {

WebServer gServer(80);
uint32_t gRestartAt = 0;
uint32_t gButtonSince = 0;
int gButtonPin = -1;  // the button of the board that is pulled low when pressed (the BOOT button)
kit::PageParts gPage;

std::string password() { return kit::hooks().webPassword ? kit::hooks().webPassword() : std::string(); }

void redirectToPortal() {
    gServer.sendHeader("Location", String("http://") + wifi_manager::ip() + "/", true);
    gServer.send(302, "text/plain", "");
}

// The captive portal: the probes of the phones and computers that ask whether the network has internet. A redirect makes them open the page.
void probe() {
    if (wifi_manager::accessPointActive()) {
        redirectToPortal();
    } else {
        gServer.send(204, "text/plain", "");
    }
}

void handleRoot() {
    if (wifi_manager::accessPointActive() && gServer.hostHeader() != wifi_manager::ip() && gServer.hostHeader().indexOf(".local") < 0) {
        redirectToPortal();
        return;
    }
    if (!authorized()) return;
    gServer.sendHeader("Cache-Control", "no-store");
    // the page is sent in pieces from flash (the shared parts and the product's), with the length of all of them: no copy of it in RAM
    std::vector<kit::Chunk> chunks = kit::pageChunks(gPage);
    gServer.setContentLength(kit::pageSize(chunks));
    gServer.send(200, "text/html", "");
    for (const kit::Chunk& c : chunks) gServer.sendContent_P(c.data, c.size);
}

void handleWifiScan() {
    if (!authorized()) return;
    String ssids[24];
    int rssis[24];
    bool secured[24];
    int n = wifi_manager::scan(ssids, rssis, secured, 24);
    sp::Json j = sp::Json::object();
    if (n < 0) {
        j.set("scanning", sp::Json::boolean(true));
        return sendJson(200, j);
    }
    j.set("scanning", sp::Json::boolean(false));
    sp::Json list = sp::Json::array();
    for (int i = 0; i < n; i++) {
        sp::Json o = sp::Json::object();
        o.set("ssid", sp::Json::string(ssids[i].c_str()));
        o.set("rssi", sp::Json::integer(rssis[i]));
        o.set("secured", sp::Json::boolean(secured[i]));
        list.push(o);
    }
    j.set("networks", list);
    sendJson(200, j);
}

void handleWifiSave() {
    if (!authorized()) return;
    sp::Json body;
    if (!readBody(body) || !body.isObject()) return sendError(400, "the body is not a JSON object");
    const sp::Json* ssid = body.get("ssid");
    const sp::Json* pass = body.get("password");
    if (ssid == nullptr || !ssid->isString() || ssid->asString().empty() || ssid->asString().size() > 32) return sendError(400, "the network name must have 1 to 32 bytes");
    std::string p = pass != nullptr && pass->isString() ? pass->asString() : "";
    if (!p.empty() && (p.size() < 8 || p.size() > 63)) return sendError(400, "the password must have 8 to 63 characters (or none for an open network)");
    store::saveWifi(ssid->asString().c_str(), p.c_str());
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
    restartSoon();
}

void handleReboot() {
    if (!authorized()) return;
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
    restartSoon();
}

void handleReset() {
    if (!authorized()) return;
    if (kit::hooks().resetSettings) kit::hooks().resetSettings();
    store::factoryReset();
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
    restartSoon();
}

// ---- pairing (devices that are Sendspin clients)

void handlePairingGet() {
    if (!authorized()) return;
    sp::Json j = sp::Json::object();
    j.set("token", sp::Json::string(kit::pairing::token().c_str()));
    sp::Json list = sp::Json::array();
    for (const sp::PairingRecord& r : kit::pairing::records().all()) {
        sp::Json o = sp::Json::object();
        o.set("id", sp::Json::string(r.peerId));
        o.set("name", sp::Json::string(r.name));
        list.push(o);
    }
    j.set("records", list);
    // code-based pairing: the static code of the device and the state of its pairing window (opened by holding the BOOT button for two seconds)
    j.set("codeAvailable", sp::Json::boolean(kit::pairing::codeAvailable()));
    j.set("code", sp::Json::string(kit::pairing::staticCodeGrouped().c_str()));
    j.set("window", sp::Json::string(kit::pairing::windowState()));
    j.set("windowLeft", sp::Json::integer((int64_t)kit::pairing::windowSecondsLeft()));
    sendJson(200, j);
}

void handlePairingRemove() {
    if (!authorized()) return;
    sp::Json body;
    if (!readBody(body) || !body.isObject()) return sendError(400, "the body is not a JSON object");
    const sp::Json* id = body.get("id");
    if (id == nullptr || !id->isString() || !kit::pairing::records().remove(id->asString())) return sendError(404, "no such pairing");
    kit::pairing::saveRecords();
    if (kit::hooks().pairingChanged) kit::hooks().pairingChanged();
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
}

void handlePairingRegenerate() {
    if (!authorized()) return;
    kit::pairing::regenerate();
    if (kit::hooks().pairingChanged) kit::hooks().pairingChanged();
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
}

void handlePairingNewCode() {
    if (!authorized()) return;
    kit::pairing::regenerateCode();
    if (kit::hooks().pairingChanged) kit::hooks().pairingChanged();
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
}

void handleUpdateDone() {
    if (!authorized()) return;
    bool ok = !Update.hasError();
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(ok));
    sendJson(ok ? 200 : 500, j);
    if (ok) restartSoon();
}

void handleUpdateData() {
    std::string pw = password();
    if (!pw.empty() && !gServer.authenticate("admin", pw.c_str())) return;  // the answer of the final handler asks for the password
    HTTPUpload& up = gServer.upload();
    if (up.status == UPLOAD_FILE_START) {
        Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (up.status == UPLOAD_FILE_WRITE) {
        Update.write(up.buf, up.currentSize);
    } else if (up.status == UPLOAD_FILE_END) {
        Update.end(true);
    } else if (up.status == UPLOAD_FILE_ABORTED) {
        Update.abort();
    }
}

void handleNotFound() {
    if (wifi_manager::accessPointActive()) {
        redirectToPortal();  // any other name or path on the setup network leads to the page
        return;
    }
    gServer.send(404, "text/plain", "Not found");
}

}  // namespace

WebServer& server() { return gServer; }

bool authorized() {
    std::string pw = password();
    if (pw.empty()) return true;
    if (gServer.authenticate("admin", pw.c_str())) return true;
    gServer.requestAuthentication(BASIC_AUTH, kit::config().productName);
    return false;
}

void sendJson(int code, const sp::Json& json) { gServer.send(code, "application/json", json.dump().c_str()); }

void sendError(int code, const char* text) {
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(false));
    j.set("error", sp::Json::string(text));
    sendJson(code, j);
}

bool readBody(sp::Json& out) {
    String body = gServer.arg("plain");
    if (body.length() == 0 || body.length() > 4096) return false;
    return sp::Json::parse(body.c_str(), body.length(), out);
}

void restartSoon() { gRestartAt = millis() + 1200; }

void begin(const kit::PageParts& page) {
    gPage = page;
    gButtonPin = board::current().buttonPin();
    if (gButtonPin >= 0) pinMode(gButtonPin, INPUT_PULLUP);
    gServer.on("/", HTTP_GET, handleRoot);
    gServer.on("/api/wifi/scan", HTTP_GET, handleWifiScan);
    gServer.on("/api/wifi", HTTP_POST, handleWifiSave);
    gServer.on("/api/reboot", HTTP_POST, handleReboot);
    gServer.on("/api/reset", HTTP_POST, handleReset);
    gServer.on("/api/update", HTTP_POST, handleUpdateDone, handleUpdateData);
    if (page.pairing) {
        gServer.on("/api/pairing", HTTP_GET, handlePairingGet);
        gServer.on("/api/pairing/remove", HTTP_POST, handlePairingRemove);
        gServer.on("/api/pairing/regenerate", HTTP_POST, handlePairingRegenerate);
        gServer.on("/api/pairing/newcode", HTTP_POST, handlePairingNewCode);
    }
    // the probes of the operating systems for a captive portal
    for (const char* path : {"/generate_204", "/gen_204", "/hotspot-detect.html", "/library/test/success.html", "/connecttest.txt", "/ncsi.txt", "/redirect",
                             "/canonical.html", "/success.txt", "/fwlink"}) {
        gServer.on(path, HTTP_GET, probe);
    }
    gServer.onNotFound(handleNotFound);
}

void start() { gServer.begin(); }

void loop() {
    gServer.handleClient();
    if (gRestartAt != 0 && (int32_t)(millis() - gRestartAt) >= 0) ESP.restart();
    // the BOOT button held for two seconds opens (or cancels) the pairing window; held for 10 seconds it erases the settings and the network (the way back when the web password is lost)
    if (gButtonPin >= 0 && gPage.pairing) kit::pairing::buttonState(digitalRead(gButtonPin) == LOW, millis());
    if (gButtonPin >= 0 && digitalRead(gButtonPin) == LOW) {
        if (gButtonSince == 0) gButtonSince = millis();
        if (millis() - gButtonSince > 10000) {
            if (kit::hooks().resetSettings) kit::hooks().resetSettings();
            store::factoryReset();
            ESP.restart();
        }
    } else {
        gButtonSince = 0;
    }
}

}  // namespace web_core
