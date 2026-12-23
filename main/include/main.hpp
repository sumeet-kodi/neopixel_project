#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>

#include "animations.hpp"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace app {

constexpr int kLedPin = 48;
constexpr size_t kLedCount = 64;
constexpr uint8_t kBrightness = 80;
constexpr std::chrono::milliseconds kFrameDelay{30};
constexpr uint32_t kFramesPerAnim = 150;

using AnimationFn = void (*)(driver::NeopixelDriver&, uint32_t);

struct AnimationEntry {
    const char* name;
    AnimationFn run;
};

}  // namespace app

extern "C" void app_main(void);
