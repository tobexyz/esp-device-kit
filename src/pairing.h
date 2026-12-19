// The pairing of a device that is a Sendspin client (the speaker, the visualizer): its pairing PSK (a secret of the device, shown as the pairing token), the
// pairing records (a long-term PSK per server) in the flash, and the numbers the web page needs. The protocol itself is in esp-sendspin-core (Session).
#pragma once
#include <Arduino.h>

#include "pairing_records.h"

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

/// A new pairing PSK: the old token stops working; the servers that are paired stay.
void regenerate();

}  // namespace pairing
}  // namespace kit
