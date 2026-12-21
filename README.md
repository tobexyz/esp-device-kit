# esp-device-kit

The parts that the ESP32 firmwares have in common, whatever they do, so that they are written, fixed and tested once:

- Wi-Fi with the **setup portal** (an open access point and a captive portal when there is no network) and the **best-AP selection and roaming** between access points of the same SSID,
- the **web server** with the shared page (Wi-Fi, system, firmware update, factory reset), the password (HTTP Basic), a little JSON for its own routes (`mini_json`),
- the **settings store** (NVS: strings and bytes under keys of the product) and the **event log**,
- the **board** interface (the YB-ESP32-S3-DAC with its TLV320DAC3101) and the **audio output** (I2S, a block every 5 ms, test tone, volume curve).
  A firmware without audio (the visualizer) defines `-DKIT_NO_AUDIO`: the audio output and the YB board are not built, and `board_generic.cpp` gives it a board with the BOOT button only (GPIO 0, GPIO 9 on the ESP32-C3). The library then needs neither the DAC libraries nor the I2S driver.

## The layers

```
esp-sendspin-core     the protocol (no Arduino): sessions, Noise, pairing, CPace, codecs
esp-device-kit        this repository: what every firmware needs; it knows nothing of Sendspin
esp-sendspin-device   builds on both: the identity, the pairing of a client (token, records, static code, window, its page card), the player sink
a product             esp-multiroom-server, esp-speaker, esp-musicvisualizer; a device that is not about Sendspin uses only this kit
```
The kit has no dependency on the core and no Sendspin names; the test `kit_has_no_sendspin_dependency` fails if one comes in. A library for a kind of device extends the kit
through `PageParts` (`systemCards`, `extraScript`), the hooks of `kit::Hooks` (`buttonReleased`, `resetSettings`), `web_core::server()` and `store`.

Used by [esp-sendspin-device](https://github.com/tobexyz/esp-sendspin-device) and the products.

> **Status.** Under construction (see `.claude/specs/2026-12-18-device-kit/` and, for the layers, `.claude/specs/2026-12-20-layers/` in esp-sendspin-device).

## Use

PlatformIO (pioarduino platform, Arduino core 3.x): `lib_deps = https://github.com/tobexyz/esp-device-kit.git#<tag>`. A product also lists the DAC library `https://github.com/yellobyte/TLV320DAC3101.git` in its own `lib_deps`: the kit names them, PlatformIO takes them from the product's list.

## Tests

```
cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
```
Only the plain C++ parts (the test tone, the volume curve, the rules of the Wi-Fi manager, the assembly of the page) are tested on the computer; the code that needs the Arduino core is built by the CI of the firmwares that use the kit.

## License

GNU General Public License version 3 (see `LICENSE`).

## Trademarks

Sendspin is a trademark of the Open Home Foundation. This project is independent: it is not affiliated with, endorsed by or certified by the Open Home Foundation (see the
[trademark policy](https://github.com/Sendspin/spec/blob/main/TRADEMARKS.md)).
