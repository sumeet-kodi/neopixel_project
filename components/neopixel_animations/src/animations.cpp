#include "animations.hpp"

namespace app {
namespace {

constexpr uint32_t kBreathePeriodFrames = 100;
constexpr uint32_t kBreatheHalfPeriodFrames = kBreathePeriodFrames / 2;
constexpr uint8_t kBreatheStepDelta = 5;
constexpr uint32_t kAlternateHoldFrames = 8;
constexpr uint32_t kAlternateStates = 2;
constexpr size_t kEvenDivisor = 2;

constexpr driver::RgbColor kColorOrange{255, 80, 0};
constexpr driver::RgbColor kColorBlue{0, 80, 255};
constexpr driver::RgbColor kColorPink{255, 0, 120};

}  // namespace

void anim_breathe(driver::NeopixelDriver& strip, uint32_t step) {
    const uint32_t phase = step % kBreathePeriodFrames;
    uint8_t level = 0;

    if (phase < kBreatheHalfPeriodFrames) {
        level = static_cast<uint8_t>(phase * kBreatheStepDelta);
    } else {
        level = static_cast<uint8_t>((kBreathePeriodFrames - 1U - phase) * kBreatheStepDelta);
    }

    strip.fill({0, level, level});
}

void anim_chase(driver::NeopixelDriver& strip, uint32_t step) {
    const size_t count = strip.led_count();
    if (count == 0) {
        return;
    }
    strip.clear();
    const size_t dot = step % count;
    strip.set_pixel(dot, kColorOrange);
}

void anim_alternate(driver::NeopixelDriver& strip, uint32_t step) {
    const size_t count = strip.led_count();
    if (count == 0) {
        return;
    }
    const bool flip = ((step / kAlternateHoldFrames) % kAlternateStates) == 0;

    for (size_t i = 0; i < count; ++i) {
        const bool is_even = (i % kEvenDivisor) == 0;
        strip.set_pixel(i, (is_even == flip) ? kColorBlue : kColorPink);
    }
}

void anim_wipe(driver::NeopixelDriver& strip, uint32_t step) {
    const size_t count = strip.led_count();
    if (count == 0) {
        return;
    }
    const size_t dot = step % count;
    if (dot == 0) {
        strip.clear();
    }
    strip.set_pixel(dot, kColorPink);
}

}  // namespace app
