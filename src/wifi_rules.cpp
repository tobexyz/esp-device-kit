#include "wifi_rules.h"

#include <cctype>
#include <cstdio>

namespace kit {

std::string hostNameFrom(const std::string& name, const std::string& fallback) {
    std::string h;
    for (char c : name) {
        if (isalnum((unsigned char)c)) h += (char)tolower((unsigned char)c);
        else if (c == ' ' || c == '-' || c == '_') h += '-';
    }
    while (!h.empty() && h.front() == '-') h.erase(h.begin());
    while (!h.empty() && h.back() == '-') h.pop_back();
    return h.empty() ? fallback : h;
}

std::string accessPointName(const std::string& prefix, uint8_t macByte4, uint8_t macByte5) {
    char buf[8];
    snprintf(buf, sizeof(buf), "%02X%02X", macByte4, macByte5);
    return prefix + "-" + buf;
}

bool isWeakSignal(int rssi, int weakThreshold) { return rssi < weakThreshold; }

bool worthMoving(int currentRssi, int candidateRssi, int betterBy) { return candidateRssi >= currentRssi + betterBy; }

}  // namespace kit
