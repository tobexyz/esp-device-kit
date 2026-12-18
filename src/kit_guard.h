// A scoped lock of a FreeRTOS mutex (the same one every task of the firmwares uses).
#pragma once
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace kit {

class Guard {
public:
    explicit Guard(SemaphoreHandle_t m) : m_(m) { xSemaphoreTake(m_, portMAX_DELAY); }
    ~Guard() { xSemaphoreGive(m_); }

private:
    SemaphoreHandle_t m_;
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;
};

}  // namespace kit
