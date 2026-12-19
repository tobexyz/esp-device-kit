# Tasks: esp-device-kit

Rules: tests first for what can be pure; the firmware is built only by CI (the sandbox cannot reach the PlatformIO registry); feature branches; no pull request unless asked; commit messages without trailers; the owner tags.

- [x] D1. Skeleton: `library.json`, `src/`, CMake host tests, CI (host tests only; the Arduino code is built by the CI of the firmwares).
- [x] D2. Move `tone` and `volume_curve` with their tests (`test_tone`); `esp-speaker` takes them from the kit.
- [x] D3. Moved `event_log`, `board` (+ `board_yb_esp32_s3_dac`), `audio_out` with `setControls` (the speaker applies its settings through it); namespace of `tone` and `volume_curve` is `kit` now. Built by the CI of esp-speaker (branch `feat/use-device-kit`).
- [x] D4. Move `speaker_sink` with the observer interface; the speaker sets the observer to its settings.
- [x] D5. `Config`/`Hooks` (`kit_config.h`; hooks: `deviceName`, `busy`, `onMdnsStarted`, `onNetworkReady`), `store` (Wi-Fi, identity, `getString`/`putString`, `factoryReset` with the product's `resetKeys`), `wifi_manager`; the pure rules (`wifi_rules`: host name, setup network name, weak signal, worth moving) have host tests. Built by the CI of esp-speaker (`feat/use-device-kit`).
- [x] D6. `web_core` (generic routes, auth, captive portal, Wi-Fi scan and save, restart, reset, update, the BOOT button) and the page parts (`web_page`: `PageParts`, `pageChunks`, `assemblePage`; the page is sent in pieces from flash with its total length). The page of the speaker is the old page put together from the parts: the host test of esp-speaker (`test_page`) compares it with the old page (byte for byte except the script, which has the common lines first; the same lines, one line split in two).
- [ ] D7. `esp-speaker` on the kit (a branch off `feat/sendspin-speaker`; the files that moved are removed), CI green.
- [ ] D8. README (how a product uses the kit, the pinned core tag), docs of the hooks, `THIRD_PARTY_NOTICES.md` (the DAC library the board uses is a dependency of the kit: say so).
- [ ] D9. (owner) Tag `v0.1.0`; the speaker pins it; listening, sync, roaming and portal checks on the two boards.
- [ ] D10. `esp-multiroom-server` takes the kit by tag.
- [ ] D11. Later: `esp-musicvisualizer` on the kit.
