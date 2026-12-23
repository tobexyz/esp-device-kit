#include "event_log.h"

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include <esp_attr.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <stdarg.h>

namespace event_log {

namespace {
const int kLines = 40;
const int kLen = 120;
char gBuf[kLines][kLen];
uint32_t gCount = 0;
SemaphoreHandle_t gMutex = nullptr;

// The last lines, kept in the RTC memory, which a restart after a crash does not clear: the log of the next run says what happened just before the reset (and why it reset).
const uint32_t kMagic = 0x4C4F4721;  // "LOG!"
const int kKept = 8;
struct Kept {
    uint32_t magic;
    uint32_t count;
    char lines[kKept][kLen];
    char watchdog[kLen];  // what ran on each core when the task watchdog fired (written by the handler below)
    char failure[kLen];   // the last allocation that failed, by whom (written by the callback below)
    uint32_t failures;    // how many failed since the start
};
RTC_NOINIT_ATTR Kept gKept;

const char* resetName(esp_reset_reason_t r) {
    switch (r) {
        case ESP_RST_POWERON: return "power on";
        case ESP_RST_SW: return "restart by the program";
        case ESP_RST_PANIC: return "CRASH (exception or abort)";
        case ESP_RST_INT_WDT: return "CRASH (interrupt watchdog)";
        case ESP_RST_TASK_WDT: return "CRASH (task watchdog)";
        case ESP_RST_WDT: return "CRASH (watchdog)";
        case ESP_RST_BROWNOUT: return "BROWNOUT (the supply voltage fell)";
        case ESP_RST_DEEPSLEEP: return "deep sleep";
        case ESP_RST_EXT: return "reset pin";
        default: return "unknown";
    }
}

// The functions of FreeRTOS that name the task that runs on a core are called differently in the versions of ESP-IDF (the old name or the new one): both are declared weak here, the one that
// exists is used.
extern "C" {
TaskHandle_t xTaskGetCurrentTaskHandleForCPU(BaseType_t core) __attribute__((weak));
TaskHandle_t xTaskGetCurrentTaskHandleForCore(BaseType_t core) __attribute__((weak));
}

TaskHandle_t runningOn(int core) {
    if (xTaskGetCurrentTaskHandleForCore != nullptr) return xTaskGetCurrentTaskHandleForCore(core);
    if (xTaskGetCurrentTaskHandleForCPU != nullptr) return xTaskGetCurrentTaskHandleForCPU(core);
    return nullptr;
}

void keep(const char* line) {
    gKept.count++;
    strlcpy(gKept.lines[gKept.count % kKept], line, kLen);
}
}  // namespace

// Called by the task watchdog when it fires, in the interrupt, before it resets the chip (ESP-IDF declares it weak). The task that was running on each core is the one that did not let the idle
// task run for 5 seconds (or the idle task itself, when something else keeps it from feeding the watchdog).
extern "C" void esp_task_wdt_isr_user_handler(void) {
    char* out = gKept.watchdog;
    int n = snprintf(out, kLen, "watchdog: ");
    for (int core = 0; core < 2 && n > 0 && n < kLen - 24; core++) {
        TaskHandle_t t = runningOn(core);
        n += snprintf(out + n, kLen - n, "core %d runs %s; ", core, t != nullptr ? pcTaskGetName(t) : "?");
    }
}

// Called by the heap whenever an allocation fails, by whatever code asked (ours, the Wi-Fi, the TCP stack, a library): a failed allocation often ends in abort() somewhere else, without a word.
// It writes into the RTC memory without a lock and without allocating, and the log of the next run says it.
void failedAlloc(size_t size, uint32_t caps, const char* function) {
    gKept.failures++;
    snprintf(gKept.failure, kLen, "alloc failed: %u bytes, caps 0x%x, by %s (%u failed so far)", (unsigned)size, (unsigned)caps, function != nullptr ? function : "?", (unsigned)gKept.failures);
}

void begin() {
    gMutex = xSemaphoreCreateMutex();
    esp_reset_reason_t reason = esp_reset_reason();
    // copy what the last run logged before it ended (only after a restart: after power on the RTC memory holds anything), then start the record of this run
    static char before[kKept][kLen];
    int n = 0;
    if (reason != ESP_RST_POWERON && gKept.magic == kMagic) {
        uint32_t from = gKept.count >= (uint32_t)kKept ? gKept.count - kKept + 1 : 1;
        for (uint32_t i = from; i <= gKept.count && n < kKept; i++) strlcpy(before[n++], gKept.lines[i % kKept], kLen);
    }
    static char failure[kLen];
    failure[0] = 0;
    if (reason != ESP_RST_POWERON && gKept.magic == kMagic && gKept.failure[0] != 0) strlcpy(failure, gKept.failure, kLen);
    static char watchdog[kLen];
    watchdog[0] = 0;
    if (reason == ESP_RST_TASK_WDT && gKept.magic == kMagic) strlcpy(watchdog, gKept.watchdog, kLen);
    gKept.magic = kMagic;
    gKept.count = 0;
    memset(gKept.lines, 0, sizeof(gKept.lines));
    memset(gKept.watchdog, 0, sizeof(gKept.watchdog));
    memset(gKept.failure, 0, sizeof(gKept.failure));
    gKept.failures = 0;
    heap_caps_register_failed_alloc_callback(failedAlloc);
    add("reset: %s", resetName(reason));
    if (failure[0] != 0) add("%s", failure);
    if (watchdog[0] != 0) add("%s", watchdog);
    for (int i = 0; i < n; i++) add("was: %s", before[i]);
}

void add(const char* format, ...) {
    char text[kLen - 14];
    va_list ap;
    va_start(ap, format);
    vsnprintf(text, sizeof(text), format, ap);
    va_end(ap);
    uint32_t ms = millis();
    char line[kLen];
    snprintf(line, sizeof(line), "[%lu.%01lu s] %s", (unsigned long)(ms / 1000), (unsigned long)((ms % 1000) / 100), text);
    Serial.println(line);
    if (gMutex == nullptr) return;
    xSemaphoreTake(gMutex, portMAX_DELAY);
    strlcpy(gBuf[gCount % kLines], line, kLen);
    gCount++;
    if (gKept.magic == kMagic) keep(line);
    xSemaphoreGive(gMutex);
}

std::vector<std::string> lines() {
    std::vector<std::string> out;
    if (gMutex == nullptr) return out;
    xSemaphoreTake(gMutex, portMAX_DELAY);
    uint32_t first = gCount > (uint32_t)kLines ? gCount - kLines : 0;
    for (uint32_t i = first; i < gCount; i++) out.push_back(gBuf[i % kLines]);
    xSemaphoreGive(gMutex);
    return out;
}

}  // namespace event_log
