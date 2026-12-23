#pragma once

#include <cstdint>

#include "neopixel_driver.hpp"

namespace app {

/// Renders one frame of a Cyan breathing pulse onto `strip` for `step`.
/// Postcondition: modifies `strip` canvas only; caller must invoke `strip.show()`.
void anim_breathe(driver::NeopixelDriver& strip, uint32_t step);

/// Renders one frame of a single Orange chasing dot onto `strip` for `step`.
/// No-op if `strip.led_count() == 0`. Caller must invoke `strip.show()`.
void anim_chase(driver::NeopixelDriver& strip, uint32_t step);

/// Renders one frame of an alternating Blue/Pink pattern onto `strip` for `step`.
/// No-op if `strip.led_count() == 0`. Caller must invoke `strip.show()`.
void anim_alternate(driver::NeopixelDriver& strip, uint32_t step);

/// Renders one frame of a progressive Pink color wipe onto `strip` for `step`.
/// No-op if `strip.led_count() == 0`. Caller must invoke `strip.show()`.
void anim_wipe(driver::NeopixelDriver& strip, uint32_t step);

}  // namespace app
