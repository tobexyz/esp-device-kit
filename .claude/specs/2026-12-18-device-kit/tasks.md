# Tasks: esp-device-kit

Rules: tests first for what can be pure; the firmware is built only by CI (the sandbox cannot reach the PlatformIO registry); feature branches; no pull request unless asked; commit messages without trailers; the owner tags.

- [ ] D1. Skeleton: `library.json`, `src/`, CMake host tests, CI (host tests; and `pio run` of a minimal example env).
- [ ] D2. Move `tone` and `volume_curve` with their tests (`test_tone`); `esp-speaker` takes them from the kit.
- [ ] D3. Move `event_log`, `board` (+ `board_yb_esp32_s3_dac`), `audio_out` with `setControls` (the speaker applies its settings through it).
- [ ] D4. Move `speaker_sink` with the observer interface; the speaker sets the observer to its settings.
- [ ] D5. `Config`/`Hooks`, `store` (generic), `wifi_manager` (hooks for the name, `busy`, the mDNS services).
- [ ] D6. `web_core` (generic routes, auth, button, update) and the page parts with `sendPage`; the host test that compares the assembled page of the speaker with the old one.
- [ ] D7. `esp-speaker` on the kit (a branch off `feat/sendspin-speaker`; the files that moved are removed), CI green.
- [ ] D8. README (how a product uses the kit, the pinned core tag), docs of the hooks, `THIRD_PARTY_NOTICES.md` (the DAC library the board uses is a dependency of the kit: say so).
- [ ] D9. (owner) Tag `v0.1.0`; the speaker pins it; listening, sync, roaming and portal checks on the two boards.
- [ ] D10. `esp-multiroom-server` takes the kit by tag.
- [ ] D11. Later: `esp-musicvisualizer` on the kit.
