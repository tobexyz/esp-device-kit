#include "kit_config.h"

namespace kit {

namespace {
Config gConfig;
Hooks gHooks;
}  // namespace

void begin(const Config& config, const Hooks& hooks) {
    gConfig = config;
    gHooks = hooks;
}

const Config& config() { return gConfig; }
const Hooks& hooks() { return gHooks; }

}  // namespace kit
