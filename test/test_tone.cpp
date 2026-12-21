#include <cmath>

#include "check.h"
#include "tone.h"
#include "volume_curve.h"

TEST(tone_plays_for_its_duration_then_silence) {
    kit::ToneGenerator t;
    t.start(48000, 440, 0.5, kit::ToneGenerator::Both, 4800);
    CHECK(t.active());
    std::vector<int16_t> out(2 * 4800);
    t.fill(out.data(), 4800);
    CHECK(!t.active());
    int peak = 0;
    for (int16_t v : out) peak = std::max(peak, (int)std::abs(v));
    CHECK(peak > 15000 && peak < 16500);  // half of the full scale
    std::vector<int16_t> more(2 * 100, 7);
    t.fill(more.data(), 100);
    for (int16_t v : more) CHECK_EQ((int)v, 0);
}

TEST(tone_one_channel_only) {
    kit::ToneGenerator t;
    t.start(48000, 1000, 0.8, kit::ToneGenerator::Left, 9600);
    std::vector<int16_t> out(2 * 9600);
    t.fill(out.data(), 9600);
    int left = 0, right = 0;
    for (int i = 0; i < 9600; i++) {
        left = std::max(left, (int)std::abs(out[i * 2]));
        right = std::max(right, (int)std::abs(out[i * 2 + 1]));
    }
    CHECK(left > 20000);
    CHECK_EQ(right, 0);
}

TEST(tone_starts_and_ends_without_a_click) {
    kit::ToneGenerator t;
    t.start(48000, 440, 1.0, kit::ToneGenerator::Both, 48000);
    std::vector<int16_t> out(2 * 48000);
    t.fill(out.data(), 48000);
    // the first and the last 10 ms rise and fall: no sample jumps
    int maxStep = 0;
    for (int i = 1; i < 48000; i++) maxStep = std::max(maxStep, (int)std::abs(out[i * 2] - out[(i - 1) * 2]));
    CHECK(maxStep < 2200);  // a full scale 440 Hz sine moves at most 2 * pi * 440 / 48000 * 32767 = 1887 per sample
    CHECK(std::abs(out[0]) < 100);
    CHECK(std::abs(out[(48000 - 1) * 2]) < 200);
}

TEST(tone_stop_and_restart) {
    kit::ToneGenerator t;
    t.start(48000, 440, 0.5, kit::ToneGenerator::Both, 48000);
    t.stop();
    CHECK(!t.active());
    int16_t out[8];
    t.fill(out, 4);
    for (int16_t v : out) CHECK_EQ((int)v, 0);
    t.start(48000, 440, 0.5, kit::ToneGenerator::Right, 480);
    CHECK(t.active());
}

TEST(volume_curve_is_monotonic_and_covers_the_range) {
    CHECK_EQ(kit::volumeRegister(0), 0);
    CHECK_EQ(kit::volumeRegister(100), 127);
    int last = 0;
    for (int p = 1; p <= 100; p++) {
        int r = kit::volumeRegister(p);
        CHECK(r >= last);
        CHECK(r >= 1 && r <= 127);
        last = r;
    }
    CHECK(kit::volumeRegister(1) < kit::volumeRegister(50));
    CHECK(kit::volumeRegister(50) < kit::volumeRegister(100));
    CHECK(kit::volumeDecibels(100) > -0.01);
    CHECK(kit::volumeDecibels(1) < -40.0);
    CHECK(kit::volumeDecibels(-5) < -78.0);
    CHECK_EQ(kit::volumeRegister(250), 127);
}

TEST(gain_of_the_output_driver_is_kept_between_zero_and_nine_decibels) {
    CHECK_EQ(kit::clampGainDb(-3), 0);
    CHECK_EQ(kit::clampGainDb(0), 0);
    CHECK_EQ(kit::clampGainDb(6), 6);
    CHECK_EQ(kit::clampGainDb(9), 9);
    CHECK_EQ(kit::clampGainDb(10), 9);  // the driver of the DAC takes 0 to 9 dB
    CHECK_EQ(kit::clampGainDb(1000), 9);
}
