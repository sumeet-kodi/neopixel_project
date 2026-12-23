#include "main.hpp"

#include "esp_timer.h"

namespace {

constexpr const char* kLogTag = "app_main";

constexpr std::array<app::AnimationEntry, 4> kAnimations = {{
    {"Breathe", app::anim_breathe},
    {"Chase", app::anim_chase},
    {"Alternate", app::anim_alternate},
    {"Wipe", app::anim_wipe},
}};

}  // namespace

extern "C" void app_main(void) {
    hal::NeopixelHal hal(app::kLedPin);
    driver::NeopixelDriver strip(hal, app::kLedCount);

    if (strip.init() != hal::Status::kOk) {
        ESP_LOGE(kLogTag, "Failed to initialize NeoPixel strip");
        return;
    }

    strip.set_brightness(app::kBrightness);

    size_t anim_index = 0;
    uint32_t step = 0;
    ESP_LOGI(kLogTag, "Starting animation: %s", kAnimations[anim_index].name);

    while (true) {
        const int64_t frame_start_us = esp_timer_get_time();
        kAnimations[anim_index].run(strip, step);
        if (strip.show() != hal::Status::kOk) {
            ESP_LOGE(kLogTag, "Failed to transmit LED frame at step %lu",
                     static_cast<unsigned long>(step));
        }
        const int64_t frame_elapsed_us = esp_timer_get_time() - frame_start_us;

        ++step;
        if (step >= app::kFramesPerAnim) {
            step = 0;
            anim_index = (anim_index + 1) % kAnimations.size();
            const UBaseType_t stack_free_words = uxTaskGetStackHighWaterMark(nullptr);
            ESP_LOGI(kLogTag, "Switching to %s (last frame: %lld us, stack free: %lu words)",
                     kAnimations[anim_index].name, static_cast<long long>(frame_elapsed_us),
                     static_cast<unsigned long>(stack_free_words));
        }

        vTaskDelay(pdMS_TO_TICKS(app::kFrameDelay.count()));
    }
}
