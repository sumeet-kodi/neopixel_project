#include "animations.hpp"  // Matching header

namespace app {

// Animation 1: All 64 LEDs smoothly fade in and out (Cyan)
void anim_breathe(driver::NeopixelDriver& strip, uint32_t step) {
    const uint32_t phase = step % 100;  // Counts 0..99 then repeats
    uint8_t level = 0;

    if (phase < 50) {
        level = static_cast<uint8_t>(phase * 5);         // Fade UP (0 -> 245)
    } else {
        level = static_cast<uint8_t>((99 - phase) * 5);  // Fade DOWN (245 -> 0)
    }

    strip.fill({0, level, level});
}

// Animation 2: One bright Orange dot chases across LED 0 -> 63
void anim_chase(driver::NeopixelDriver& strip, uint32_t step) {
    strip.clear();                                // Turn off previous LED
    const size_t dot = step % strip.led_count();  // 0, 1, 2, ..., 63, 0...
    strip.set_pixel(dot, {255, 80, 0});           // Paint Orange dot
}

// Animation 3: Even and odd LEDs swap Blue and Pink every 8 frames
void anim_alternate(driver::NeopixelDriver& strip, uint32_t step) {
    const bool flip = ((step / 8) % 2) == 0;

    for (size_t i = 0; i < strip.led_count(); ++i) {
        const bool is_even = (i % 2) == 0;
        if (is_even == flip) {
            strip.set_pixel(i, {0, 80, 255});   // Blue
        } else {
            strip.set_pixel(i, {255, 0, 120});  // Pink
        }
    }
}

// Animation 4: Fills LEDs 0 -> 63 Pink one by one, then clears and repeats
void anim_wipe(driver::NeopixelDriver& strip, uint32_t step) {
    const size_t dot = step % strip.led_count();  // 0..63
    if (dot == 0) {
        strip.clear();  // Start fresh from black when back at LED 0
    }
    strip.set_pixel(dot, {255, 0, 120});  // Paint LED #dot Pink
}

}  // namespace app
