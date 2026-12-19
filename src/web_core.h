// The web server of the firmwares: the routes that every product has (the page, the captive portal, the Wi-Fi scan and save, restart, factory reset, the firmware
// update, the BOOT button held for 10 seconds) and the helpers for the routes of the product. The page comes from web_page.h (the shared parts and the product's).
#pragma once
#include <WebServer.h>

#include "json.h"
#include "web_page.h"

namespace web_core {

/// Registers the routes of the kit on the server and gives the page. Call after kit::begin(), the store, the board and the Wi-Fi manager are set up.
/// The product registers its own routes on {@link server()} after that (/api/status ...), then calls {@link start()}.
void begin(const kit::PageParts& page);
void start();
/// Call from loop().
void loop();

WebServer& server();

/// Asks for the password (HTTP Basic, user "admin") if the product has one. @return true if the request may go on; false: the answer is already sent
bool authorized();
void sendJson(int code, const sp::Json& json);
void sendError(int code, const char* text);
/// The JSON body of the request (at most 4096 bytes).
bool readBody(sp::Json& out);
/// Restarts the device in a moment (after the answer has been sent).
void restartSoon();

}  // namespace web_core
