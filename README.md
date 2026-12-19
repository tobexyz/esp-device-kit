# esp-device-kit

The parts that the ESP32 firmwares of the sister projects have in common, so that they are written, fixed and tested once:

- Wi-Fi with the **setup portal** (an open access point and a captive portal when there is no network) and the **best-AP selection and roaming** between access points of the same SSID,
- the **web server** with the shared page (Wi-Fi, system, firmware update, factory reset), the password (HTTP Basic), the JSON helpers,
- the **settings store** (NVS) and the identity key of the device, the **event log**,
- the **board** interface (the YB-ESP32-S3-DAC with its TLV320DAC3101) and the **audio output** (I2S, a block every 5 ms, test tone, volume curve) with the **sink** (ring buffer in PSRAM and the sync controller).

Used by [esp-speaker](https://github.com/tobexyz/esp-speaker) and [esp-multiroom-server](https://github.com/tobexyz/esp-multiroom-server); the protocol comes from
[esp-sendspin-core](https://github.com/tobexyz/esp-sendspin-core).

> **Status.** Under construction. Moved from esp-speaker so far: the test tone, the volume curve, the event log, the board (YB-ESP32-S3-DAC), the audio output with its sink, the settings store, Wi-Fi, and the web server with its page
> (steps 1 to 4 of `.claude/specs/2026-12-18-device-kit/design.md`).

## Use

PlatformIO (pioarduino platform, Arduino core 3.x): `lib_deps = https://github.com/tobexyz/esp-device-kit.git#<tag>`. A product also lists `esp-sendspin-core` (the tag the kit was built with, `v1.0.0`) and the
DAC library `https://github.com/yellobyte/TLV320DAC3101.git` in its own `lib_deps`: the kit names them, PlatformIO takes them from the product's list.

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
