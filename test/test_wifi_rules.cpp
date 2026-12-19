#include "check.h"
#include "wifi_rules.h"

TEST(hostname_from_the_device_name) {
    CHECK_EQ(kit::hostNameFrom("ESP Speaker", "esp-device"), std::string("esp-speaker"));
    CHECK_EQ(kit::hostNameFrom("Living Room 2", "x"), std::string("living-room-2"));
    CHECK_EQ(kit::hostNameFrom("kitchen_radio", "x"), std::string("kitchen-radio"));
}

TEST(hostname_drops_what_a_name_can_not_have_and_trims_the_dashes) {
    CHECK_EQ(kit::hostNameFrom("Bad!Name?", "x"), std::string("badname"));
    CHECK_EQ(kit::hostNameFrom("  --a--  ", "x"), std::string("a"));
    CHECK_EQ(kit::hostNameFrom("a  b", "x"), std::string("a--b"));  // as before: a run of blanks stays a run of dashes
}

TEST(hostname_falls_back_when_nothing_is_left) {
    CHECK_EQ(kit::hostNameFrom("", "esp-speaker"), std::string("esp-speaker"));
    CHECK_EQ(kit::hostNameFrom("!!!", "esp-speaker"), std::string("esp-speaker"));
    CHECK_EQ(kit::hostNameFrom("\xC3\x84\xC3\x96", "esp-speaker"), std::string("esp-speaker"));  // non-ASCII bytes are no letters here
}

TEST(setup_network_name_has_the_prefix_and_the_last_two_mac_bytes) {
    CHECK_EQ(kit::accessPointName("Speaker", 0x0A, 0xBC), std::string("Speaker-0ABC"));
    CHECK_EQ(kit::accessPointName("Multiroom", 0xFF, 0x01), std::string("Multiroom-FF01"));
}

TEST(a_signal_at_or_above_the_limit_is_good_enough) {
    CHECK(!kit::isWeakSignal(-65, -65));
    CHECK(!kit::isWeakSignal(-40, -65));
    CHECK(kit::isWeakSignal(-66, -65));
}

TEST(another_access_point_must_be_clearly_stronger) {
    CHECK(kit::worthMoving(-75, -67, 8));   // exactly 8 dB better
    CHECK(!kit::worthMoving(-75, -68, 8));  // 7 dB: not enough, a move cuts the music for a second or two
    CHECK(kit::worthMoving(-80, -50, 8));
}
