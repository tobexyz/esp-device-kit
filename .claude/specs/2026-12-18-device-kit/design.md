# Design: esp-device-kit

All names are the ones of `esp-speaker` today (`event_log`, `wifi_manager`, `store`, `board`, `audio_out`, `speaker_sink`, `web_server`), kept as they are, so that the move is mostly a change of where the files are. Headers keep their names and `#include "..."` paths.

## What moves and what stays

| Module (speaker `src/`) | Goes to the kit | Seam to open |
|---|---|---|
| `event_log` | yes, unchanged | none |
| `board.h`, `board_yb_esp32_s3_dac` | yes | none (`volume_curve` comes with it) |
| `audio_out` | yes | **reads `state::settings()` and `settingsVersion()`** for output, volume and mute: becomes `audio_out::setControls({output, volume, muted})`, called by the product when its settings change |
| `speaker_sink` (ring in PSRAM + `SyncController`) | yes (depends on the core's `role_player.h`, `sync.h`) | **calls `state::changeSettings`** when the server sets volume, mute or delay, and uses `state::Guard`: becomes an observer `SinkObserver {onVolume, onMuted, onOutputDelay}` that the product gives; `Guard` becomes `kit::Guard` |
| `wifi_manager` | yes | **host name and mDNS TXT from `state::settings().deviceName`**, "do not roam while a stream runs" from `state::link().streaming`, and the mDNS registration of `_sendspin._tcp` from `sendspin_server`: become `Config` and hooks (`deviceName()`, `busy()`, `onMdnsReady()`); the AP prefix `Speaker-` and the default host `esp-speaker` become `Config` |
| `store` (Wi-Fi, identity, factory reset) | the generic part | the namespace `"speaker"` becomes `Config`; `loadSettings`/`saveSettings` of `spk::Settings` stay in the product (the kit offers `store::getString/putString` of one key for them) |
| `web_server` | the generic part (`web_core`): server instance, `authorized()`, JSON helpers, captive-portal probes and redirect, Wi-Fi scan and save, reboot, reset, firmware update, the button held for 10 s, restart | the password comes from a hook (`password()`), reset calls a hook (`resetSettings()`); the product registers its own routes (`status`, `settings`, `tone`...) on `web_core::server()` |
| `web_page.h` | the shared parts: styles, header, **Wi-Fi tab, System tab with the Maintenance card, the common script** (`api`, `jget`, `jpost`, `msg`, `kv`, `show`, the Wi-Fi and maintenance handlers) | the product gives its title, its tabs (Status, Audio ...), its sections and its script; `web_core::sendPage(parts)` sends head + styles + header + the nav (product tabs, then Wi-Fi and System) + the product sections + the kit sections + the scripts in chunks from PROGMEM (no 14 KB String in RAM) |
| `speaker_core/tone`, `volume_curve` | yes (host-tested, with their tests) | none |
| `speaker_core/speaker_settings`, `state`, `sendspin_server`, `main` | **stay** in `esp-speaker` | the settings of the speaker, what its status page says, its Sendspin listener |

The settings page fields `deviceName`, `webPassword` and `allowUnpaired` are a product's own (the speaker has `allowUnpaired`; the server will have other fields): the **Device card** of the System tab is a slot that the product fills (`web_core` offers the name and the password row as helpers).

## The Config and the hooks

```cpp
namespace kit {
struct Config {
    const char* productName;       // "ESP Speaker": realm of the password, default title
    const char* defaultHostName;   // "esp-speaker"
    const char* accessPointPrefix; // "Speaker" -> "Speaker-ABCD"
    const char* storeNamespace;    // "speaker" (the NVS namespace: kept, so that stored settings survive the move)
    const char* firmwareVersion;
};
struct Hooks {
    std::function<std::string()> deviceName;   // the name the user gave
    std::function<std::string()> webPassword;  // empty: open
    std::function<bool()> busy;                // a stream is running: no roaming, no scan that disturbs it
    std::function<void()> resetSettings;       // factory reset of the product's own settings
    std::function<void()> onNetworkReady;      // register mDNS services (the kit has started mDNS)
};
void begin(const Config&, const Hooks&);       // first call of setup()
}
```
The namespace string stays `"speaker"` for the speaker, so a board that is updated keeps its Wi-Fi network, its identity key and its settings.

## Order of the work (each step builds in CI and leaves the speaker working)

1. Kit skeleton, CI, pure parts moved with their tests (`tone`, `volume_curve`).
2. `event_log`, `board`, `audio_out` with `setControls`, `speaker_sink` with the observer; the speaker uses them through `lib_deps` pointing at the kit **branch** while it is built.
3. `store`, `wifi_manager` with `Config` and hooks.
4. `web_core` and the page parts; the speaker's page assembled from the kit's parts.
5. Tag `v0.1.0` (the owner tags), the speaker pins the tag; the owner's listening and roaming test.
6. `esp-multiroom-server` takes the kit by tag (its first firmware commits).
7. Later: the visualizer.

## Risks

- **A change that can only be tested on the board.** The extraction is mechanical, but the build is only done by CI (PlatformIO packages are not reachable from the assistant's sandbox) and the sound, the sync and the roaming only on the owner's boards. Mitigation: small steps, each pushed and built in CI, the owner's check at step 5, and the old branch of the speaker stays untouched until then.
- **The PROGMEM page in chunks** changes how it is sent. Mitigation: the host test that assembles the page and compares it with the old file (A2).
- **Two repositories in lock step** (kit and core, both pinned by tag): the kit pins the core tag in its `library.json` and in `platformio.ini` of the products; a product must not pin a different one (documented in the README).
