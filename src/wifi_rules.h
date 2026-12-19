// The rules of the Wi-Fi manager that need no Wi-Fi: names, and when a device with a weak signal should move to another access point. Plain C++, tested on the computer.
#pragma once
#include <cstdint>
#include <string>

namespace kit {

/// The host name (mDNS and DHCP) for the name the user gave: letters and digits in lower case, blanks, dashes and underscores as dashes, no dash at the ends;
/// {@code fallback} if nothing is left.
std::string hostNameFrom(const std::string& name, const std::string& fallback);

/// The name of the setup network: the prefix, a dash and the last two bytes of the MAC address in upper case hex ("Speaker-0ABC").
std::string accessPointName(const std::string& prefix, uint8_t macByte4, uint8_t macByte5);

/// A signal below the threshold (dBm) is weak enough to look for a better access point.
bool isWeakSignal(int rssi, int weakThreshold);

/// Another access point of the network is worth a move (it cuts the connection for a second or two) when it is at least {@code betterBy} dB stronger.
bool worthMoving(int currentRssi, int candidateRssi, int betterBy);

}  // namespace kit
