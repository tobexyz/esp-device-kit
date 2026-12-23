// The board of a firmware without an audio output (the product defines KIT_NO_AUDIO, for example the visualizer): no DAC, no I2S pins, only the button that the web server
// listens to (the BOOT button: GPIO 0 on the ESP32 and the ESP32-S3, GPIO 9 on the ESP32-C3; -DKIT_BUTTON_PIN=<pin> chooses another pin, -1 none). The audio output is not built then (audio_out.cpp, board_yb_esp32_s3_dac.cpp).
#ifdef KIT_NO_AUDIO
#include <Arduino.h>

#include "board.h"

namespace board {

Output outputFromName(const char* name) {
    if (name != nullptr && strcmp(name, "headphone") == 0) return Output::Headphone;
    if (name != nullptr && strcmp(name, "line") == 0) return Output::Line;
    return Output::Speaker;
}

namespace {

class GenericBoard : public Board {
public:
    const char* name() const override { return "ESP32"; }
    I2sPins pins() const override { return {-1, -1, -1, -1}; }
    int ledPin() const override { return -1; }
#if defined(KIT_BUTTON_PIN)
    // the product says which pin (-1: none, for a board whose GPIO 0 is not a button: the ESP32-CAM uses it for the clock of the camera)
    int buttonPin() const override { return KIT_BUTTON_PIN; }
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
    int buttonPin() const override { return 9; }
#else
    int buttonPin() const override { return 0; }
#endif
    bool init(int) override { return false; }
    bool ready() const override { return false; }
    void setOutput(Output) override {}
    void setVolume(int) override {}
    void setMuted(bool) override {}
    const char* lastError() const override { return "this firmware has no audio output"; }
};

GenericBoard gBoard;

}  // namespace

Board& current() { return gBoard; }

}  // namespace board
#endif  // KIT_NO_AUDIO
