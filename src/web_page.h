// The web page of a firmware, assembled from the shared parts (esp-device-kit) and the parts of the product. The page is sent in pieces from flash: no copy of it in RAM.
#pragma once
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

#ifndef PROGMEM
#define PROGMEM  // the tests on the computer: no flash to read from
#endif

namespace kit {

/// What a product puts into the page; all strings are HTML (the script is JavaScript) that lives as long as the firmware.
struct PageParts {
    const char* title;       // the name in the <title> and in the header (plain text)
    const char* nav;         // the buttons of the product's tabs: <button data-t="status" class="on">Status</button>...; the first one has class="on"
    const char* sections;    // the sections of those tabs: <section id="status" class="on">...</section>...
    const char* deviceCard;  // the Device card of the System tab: <div class="card"><h2>Device</h2>...</div>
    const char* script;      // the script of the product; it runs after the common script (api, jget, jpost, msg, kv, $ ...)
    const char* systemCards = nullptr;  // more cards of the System tab, after the Device card (a library for a kind of device adds its own, for example the pairing card of a Sendspin client)
    const char* extraScript = nullptr;  // the script of those cards; it runs after the common script and before the script of the product
};

struct Chunk {
    const char* data;
    size_t size;
};

/// The page in order: head, title, styles, title, header, the product's tabs, the Wi-Fi and System tabs, the common script, the product's script, the end.
std::vector<Chunk> pageChunks(const PageParts& parts);
size_t pageSize(const std::vector<Chunk>& chunks);
/// The same as one string (for the tests on the computer).
std::string assemblePage(const PageParts& parts);

}  // namespace kit
