# Requirements: esp-device-kit (the code that the speaker and the server share)

Status: spec for the owner to confirm; nothing built. Written 2026-12-18. Decided by the owner on 2026-12-18: a **separate repository** (the core stays portable C++17 without Arduino or ESP-IDF includes, so that its host tests keep working).

## Why

`esp-speaker` has about 1,900 lines of device code that `esp-multiroom-server` needs as well (decision D11 there: the server is also a speaker, and it has the same Wi-Fi setup, web page, store and log). Copying would give two copies to fix.
The visualizer (`esp-musicvisualizer`) has its own copy of the Wi-Fi and web code too; it can move to the kit later.

## Goals

- **K1. One home for the shared device code**, versioned by tags, taken by the firmwares through `lib_deps` as they take the core.
- **K2. No change for the speaker.** After the move `esp-speaker` behaves as before (same pages, same API, same settings in flash, same sound and sync). The owner's listening test on the two boards is the final check.
- **K3. Parameterised, not forked.** What differs between the products (name, default host name, access point name, storage namespace, realm of the password, the mDNS services) is given by a small `Config`; what the application owns (its settings, its status, its own web tabs) is attached by hooks.
- **K4. Tested.** What can be pure is pure and tested on the computer (CMake host tests, like `speaker_core`): the volume curve, the test tone, the page assembly, the best-AP rule, the JSON helpers. The rest is built in CI (`pio run`) for every product that uses it.
- **K5. One board interface** for the audio output (`Board`, `audio_out`), so that a second board is one file.

## Non-goals

- The Sendspin protocol (stays in `esp-sendspin-core`), the settings struct and the status of a product, and the Sendspin glue of a product (the speaker's listener, the server's player links).
- A new feature. The first version is a move with the seams below; behaviour changes are separate commits in the products.
- Other chips than the ESP32-S3 / the pioarduino platform (Arduino core 3.x).

## Acceptance criteria

- **A1.** `esp-speaker` on the kit builds in CI and its host tests pass; the files that moved are gone from its `src/`.
- **A2.** The page of the speaker is what it was: byte for byte up to and after the script; the script has the same lines, the common ones first, and one line split in two (checked by a host test of esp-speaker against the old page as a fixture).
- **A3.** The owner's two boards play in sync as before, and the Wi-Fi roaming and the setup portal work (device checks, listed in `tasks.md`).
- **A4.** `esp-multiroom-server` uses the kit for Wi-Fi, web and store, and for the local output as a member of its group, without a copy of any of these files.
