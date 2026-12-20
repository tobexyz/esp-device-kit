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

TEST(page_has_the_pairing_card_and_script_only_for_a_sendspin_client) {
    std::string plain = kit::assemblePage(kSample);
    CHECK(plain.find("id=\"pairCard\"") == std::string::npos);
    CHECK(plain.find("loadPairing") == std::string::npos);
    kit::PageParts withPairing = kSample;
    withPairing.pairing = true;
    std::string page = kit::assemblePage(withPairing);
    size_t device = page.find("DEVICE"), card = page.find("id=\"pairCard\""), maintenance = page.find("<h2>Maintenance</h2>");
    size_t common = page.find("const $=id=>document.getElementById(id);"), script = page.find("async function loadPairing"), mine = page.find("let mine=1;");
    CHECK(device < card && card < maintenance);        // the card sits in the System tab between the product's Device card and Maintenance
    CHECK(common < script && script < mine);           // after the common helpers, before the product's script
    CHECK_EQ(count(page, "id=\"pairCard\""), (size_t)1);
    // the routes the script calls
    CHECK(page.find("/api/pairing'") != std::string::npos);
    CHECK(page.find("/api/pairing/remove") != std::string::npos);
    CHECK(page.find("/api/pairing/regenerate") != std::string::npos);
}

TEST(page_pairing_card_shows_the_code_and_the_window_and_offers_a_new_code) {
    kit::PageParts parts = kSample;
    parts.pairing = true;
    std::string page = kit::assemblePage(parts);
    CHECK(page.find("id=\"pcodev\"") != std::string::npos);
    CHECK(page.find("id=\"pwin\"") != std::string::npos);
    CHECK(page.find("/api/pairing/newcode") != std::string::npos);
    CHECK(page.find("hold the BOOT button for 2 s") != std::string::npos);
    // the code card is not in the page of a product without pairing
    std::string plain = kit::assemblePage(kSample);
    CHECK(plain.find("pcodev") == std::string::npos);
}
