#include "check.h"
#include "web_page.h"

namespace {
const kit::PageParts kSample = {"My Device", "<button data-t=\"main\" class=\"on\">Main</button>", "<section id=\"main\" class=\"on\">MAIN</section>\n",
                                " <div class=\"card\"><h2>Device</h2>DEVICE</div>\n", "let mine=1;\n"};

size_t count(const std::string& text, const std::string& what) {
    size_t n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + what.size())) n++;
    return n;
}
}  // namespace

TEST(page_has_the_title_in_the_head_and_in_the_header) {
    std::string page = kit::assemblePage(kSample);
    CHECK(page.find("<title>My Device</title>") != std::string::npos);
    CHECK(page.find("<h1 id=\"title\">My Device</h1>") != std::string::npos);
}

TEST(page_puts_the_parts_in_order) {
    std::string page = kit::assemblePage(kSample);
    size_t nav = page.find("data-t=\"main\"");
    size_t wifiButton = page.find("data-t=\"wifi\"");
    size_t systemButton = page.find("data-t=\"system\"");
    size_t main = page.find("<section id=\"main\"");
    size_t wifi = page.find("<section id=\"wifi\">");
    size_t system = page.find("<section id=\"system\">");
    size_t device = page.find("DEVICE");
    size_t maintenance = page.find("<h2>Maintenance</h2>");
    size_t common = page.find("const $=id=>document.getElementById(id);");
    size_t mine = page.find("let mine=1;");
    size_t end = page.find("</script></body></html>");
    CHECK(nav < wifiButton && wifiButton < systemButton);  // the product's tabs come first, then Wi-Fi and System
    CHECK(systemButton < main && main < wifi && wifi < system);
    CHECK(system < device && device < maintenance);        // the product's Device card is the first card of the System tab
    CHECK(maintenance < common && common < mine && mine < end);  // the common script runs before the product's
    CHECK(end + std::string("</script></body></html>").size() == page.size() || page.substr(end) == "</script></body></html>");
}

TEST(page_chunks_add_up_to_the_page) {
    std::vector<kit::Chunk> chunks = kit::pageChunks(kSample);
    std::string joined;
    for (const kit::Chunk& c : chunks) joined.append(c.data, c.size);
    CHECK_EQ(joined, kit::assemblePage(kSample));
    CHECK_EQ(kit::pageSize(chunks), joined.size());
}

TEST(page_has_each_shared_part_once) {
    std::string page = kit::assemblePage(kSample);
    CHECK_EQ(count(page, "<section id=\"wifi\">"), (size_t)1);
    CHECK_EQ(count(page, "<section id=\"system\">"), (size_t)1);
    CHECK_EQ(count(page, "<h2>Maintenance</h2>"), (size_t)1);
    CHECK_EQ(count(page, "<script>"), (size_t)1);
    CHECK_EQ(count(page, "</html>"), (size_t)1);
}

TEST(page_extra_cards_follow_the_device_card_and_the_extra_script_comes_before_the_product_script) {
    kit::PageParts parts = kSample;
    parts.systemCards = " <div class=\"card\"><h2>Extra</h2>EXTRA</div>\n";
    parts.extraScript = "let extra=1;\n";
    std::string page = kit::assemblePage(parts);
    size_t device = page.find("DEVICE"), extra = page.find("EXTRA"), maintenance = page.find("<h2>Maintenance</h2>");
    size_t common = page.find("const $=id=>document.getElementById(id);"), extraScript = page.find("let extra=1;"), mine = page.find("let mine=1;");
    CHECK(device < extra && extra < maintenance);
    CHECK(common < extraScript && extraScript < mine);
}

TEST(page_without_extra_parts_has_none) {
    std::string page = kit::assemblePage(kSample);
    CHECK(page.find("EXTRA") == std::string::npos);
    CHECK(page.find("let extra") == std::string::npos);
    CHECK(page.find("pairing") == std::string::npos && page.find("Pairing") == std::string::npos);  // the kit knows nothing of Sendspin
}

TEST(page_shows_the_reason_when_a_firmware_update_fails) {
    kit::PageParts parts = {"T", "<button data-t=\"a\" class=\"on\">A</button>", "<section id=\"a\" class=\"on\"></section>", "<div class=\"card\"></div>", "", nullptr, nullptr};
    std::string page = kit::assemblePage(parts);
    // the answer of the update route carries "error"; the page shows it instead of only "The update failed"
    size_t at = page.find("$('upd').onclick");
    CHECK(at != std::string::npos);
    std::string handler = page.substr(at, page.find("\n", at) - at);
    CHECK(handler.find("r.json()") != std::string::npos);
    CHECK(handler.find(".error") != std::string::npos);
    CHECK(handler.find("The update failed") != std::string::npos);  // still the text when there is no reason
}
