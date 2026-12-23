#pragma once  // Include this header only once

#include "neopixel_hal.hpp"  // Layer 1 (HAL)

#include <cstddef>  // size_t
#include <cstdint>  // uint8_t
#include <vector>   // std::vector (resizable list)

namespace driver {

// One LED color in normal Red-Green-Blue order (0 to 255 each)
struct RgbColor {
    uint8_t r{0};  // Red
    uint8_t g{0};  // Green
    uint8_t b{0};  // Blue
};

class NeopixelDriver {
public:
    NeopixelDriver(hal::NeopixelHal& hal, size_t led_count);  // Attach HAL + LED count

    hal::Status init();                             // Allocate buffers + start HAL
    size_t led_count() const;                       // Return number of LEDs

    void set_brightness(uint8_t brightness);        // Master brightness (0-255)
    void set_pixel(size_t index, RgbColor color);   // Paint 1 LED on canvas
    void fill(RgbColor color);                      // Paint all LEDs one color
    void clear();                                   // Turn all LEDs off on canvas
    hal::Status show();                             // Push canvas to physical LEDs

private:
    hal::NeopixelHal& hal_;            // Borrowed Layer 1 (HAL) object
    size_t led_count_;                 // Total LEDs on strip/ring
    uint8_t brightness_{255};          // Global brightness scale
    std::vector<RgbColor> pixels_;     // In-memory RGB canvas
    std::vector<uint8_t> grb_buffer_;  // Packed GRB bytes sent to HAL
};

}  
