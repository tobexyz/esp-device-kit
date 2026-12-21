#include "web_core.h"

#include <Update.h>
#include <WiFi.h>
#include <esp_system.h>

#include "board.h"
#include "kit_config.h"
#include "mini_json.h"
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

void ok() { sendJson(200, kit::json::Object().boolean("ok", true).dump()); }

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
    if (n < 0) return sendJson(200, kit::json::Object().boolean("scanning", true).dump());
    std::vector<std::string> list;
    for (int i = 0; i < n; i++) list.push_back(kit::json::Object().str("ssid", ssids[i].c_str()).num("rssi", rssis[i]).boolean("secured", secured[i]).dump());
    sendJson(200, kit::json::Object().boolean("scanning", false).raw("networks", kit::json::array(list)).dump());
}

void handleWifiSave() {
    if (!authorized()) return;
    std::string body;
    kit::json::Flat f;
    if (!readBody(body) || !f.parse(body)) return sendError(400, "the body is not a JSON object");
    std::string ssid, p;
    if (!f.getString("ssid", ssid) || ssid.empty() || ssid.size() > 32) return sendError(400, "the network name must have 1 to 32 bytes");
    f.getString("password", p);
    if (!p.empty() && (p.size() < 8 || p.size() > 63)) return sendError(400, "the password must have 8 to 63 characters (or none for an open network)");
    store::saveWifi(ssid.c_str(), p.c_str());
    ok();
    restartSoon();
}

void handleReboot() {
    if (!authorized()) return;
    ok();
    restartSoon();
}

void handleReset() {
    if (!authorized()) return;
    if (kit::hooks().resetSettings) kit::hooks().resetSettings();
    store::factoryReset();
    ok();
    restartSoon();
}


std::string gUpdateError;  // why the update failed (what the updater said), empty while it goes well

void handleUpdateDone() {
    if (!authorized()) return;
    if (gUpdateError.empty() && Update.hasError()) gUpdateError = String(Update.errorString()).c_str();
    bool done = gUpdateError.empty();
    kit::json::Object o;
    o.boolean("ok", done);
    if (!done) o.str("error", gUpdateError);
    sendJson(done ? 200 : 500, o.dump());
    if (done) restartSoon();
}

void handleUpdateData() {
    std::string pw = password();
    if (!pw.empty() && !gServer.authenticate("admin", pw.c_str())) return;  // the answer of the final handler asks for the password
    HTTPUpload& up = gServer.upload();
    if (up.status == UPLOAD_FILE_START) {
        gUpdateError.clear();
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) gUpdateError = String(Update.errorString()).c_str();  // no room for an update, or one is running
    } else if (up.status == UPLOAD_FILE_WRITE) {
        if (gUpdateError.empty() && Update.write(up.buf, up.currentSize) != up.currentSize) {
            gUpdateError = String(Update.errorString()).c_str();  // the first bytes are not a firmware (wrong file), or the flash cannot be written
            Update.abort();
        }
    } else if (up.status == UPLOAD_FILE_END) {
        if (gUpdateError.empty() && !Update.end(true)) gUpdateError = String(Update.errorString()).c_str();  // the image is not complete or not for this chip
    } else if (up.status == UPLOAD_FILE_ABORTED) {
        gUpdateError = "the upload was interrupted";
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

void sendJson(int code, const std::string& json) { gServer.send(code, "application/json", json.c_str()); }

void sendError(int code, const char* text) { sendJson(code, kit::json::Object().boolean("ok", false).str("error", text).dump()); }

bool readBody(std::string& out) {
    String body = gServer.arg("plain");
    if (body.length() == 0 || body.length() > 4096) return false;
    out.assign(body.c_str(), body.length());
    return true;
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
    // the BOOT button held for 10 seconds: the settings and the network are erased (the way back when the web password is lost); a shorter hold is told to the product
    if (gButtonPin >= 0 && digitalRead(gButtonPin) == LOW) {
        if (gButtonSince == 0) gButtonSince = millis();
        if (millis() - gButtonSince > 10000) {
            if (kit::hooks().resetSettings) kit::hooks().resetSettings();
            store::factoryReset();
            ESP.restart();
        }
    } else if (gButtonSince != 0) {
        uint32_t held = millis() - gButtonSince;
        gButtonSince = 0;
        if (kit::hooks().buttonReleased && held >= 50) kit::hooks().buttonReleased(held);  // under 50 ms is a bounce
    }
}

}  // namespace web_core
