// The pairing of a device that is a Sendspin client (the speaker, the visualizer): its pairing PSK (a secret of the device, shown as the pairing token), the
// pairing records (a long-term PSK per server) in the flash, and the numbers the web page needs. The protocol itself is in esp-sendspin-core (Session).
#pragma once
#include <Arduino.h>

#include <string>

#include "pairing_records.h"
#include "pairing_window.h"

namespace kit {
namespace pairing {

/// Loads the pairing PSK (made from the hardware random number generator on the first start) and the records. Call after kit::begin().
void begin();

sp::PairingRecords& records();
/// The pairing PSK of the device: 32 bytes.
const uint8_t* pairingPsk();

/// The version 0 pairing token of the device: its public key and its pairing PSK ("SP:0..."). A credential: whoever has it can pair any server with this device.
String token();

/// Writes the records to the flash (the session calls it through SessionHooks::recordsChanged).
void saveRecords();

/// The static pairing code of the device: 8 digits from the hardware random number generator, made at the first start and kept by a factory reset (as the pairing PSK is).
/// Shown on the web page; the operator types it into the server while the pairing window is open.
const std::string& staticCode();
/// The same as presented to people: 1234-5678.
String staticCodeGrouped();
/// A new static code (the old one stops working; the servers that are paired stay).
void regenerateCode();

/// Whether the device can offer code-based pairing: its board has a button for the gesture that opens the pairing window.
bool codeAvailable();
/// The pairing window of the device, shared by its sessions (give it to the session: SessionConfig.window). Opened and cancelled by holding the BOOT button for two seconds.
sp::PairingWindow& window();
/// Feed the state of the button from the main loop (web_core::loop does). A hold of two seconds, released before eight, opens the window, or cancels it if it is open.
void buttonState(bool pressed, uint32_t nowMs);
/// "closed", "open" or "exhausted" (open, but the fifth wrong code has been tried: a new gesture is needed), and the seconds that an open window has left.
const char* windowState();
uint32_t windowSecondsLeft();

/// A new pairing PSK: the old token stops working; the servers that are paired stay.
void regenerate();

}  // namespace pairing
}  // namespace kit
