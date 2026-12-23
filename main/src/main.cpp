#include "main.hpp"  // Matching header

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
        kAnimations[anim_index].run(strip, step);  // 1. Paint current frame
        strip.show();                              // 2. Push colors to LEDs

        ++step;
        if (step >= app::kFramesPerAnim) {         // Switch animation every 4.5 s
            step = 0;
            anim_index = (anim_index + 1) % kAnimations.size();
            ESP_LOGI(kLogTag, "Switching to animation: %s", kAnimations[anim_index].name);
        }

        vTaskDelay(pdMS_TO_TICKS(app::kFrameDelayMs));  // 3. Wait 30 ms
    }
}
