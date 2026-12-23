#pragma once  // Include this header only once

#include "neopixel_driver.hpp"  // Layer 2 (Driver)

#include <cstdint>  // uint32_t

namespace app {

// Each function paints 1 frame onto `strip` using `step` (0, 1, 2, ...).
void anim_breathe(driver::NeopixelDriver& strip, uint32_t step);    // 1. Fade in & out
void anim_chase(driver::NeopixelDriver& strip, uint32_t step);      // 2. Moving dot
void anim_alternate(driver::NeopixelDriver& strip, uint32_t step);  // 3. Even/odd swap
void anim_wipe(driver::NeopixelDriver& strip, uint32_t step);       // 4. Color wipe fill

}  // namespace app
