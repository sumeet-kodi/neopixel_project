#pragma once  // Include this header only once

#include "animations.hpp"  // Layer 3 (also brings in Driver & HAL)

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace app {

// Hardware and playback settings
constexpr int kLedPin = 48;               // NeoPixel GPIO pin
constexpr size_t kLedCount = 64;          // Total LEDs
constexpr uint8_t kBrightness = 80;       // Brightness (0-255)
constexpr uint32_t kFrameDelayMs = 30;    // ~33 frames per second
constexpr uint32_t kFramesPerAnim = 334;  // 334 * 30 ms = ~10s per animation

// Shortcut type for any animation function taking (strip, step)
using AnimationFn = void (*)(driver::NeopixelDriver&, uint32_t);

struct AnimationEntry {
    const char* name;  // Name logged to serial monitor
    AnimationFn run;   // Animation function to call
};

}  // namespace app

// ESP-IDF entry point (must keep C linkage)
extern "C" void app_main(void);
