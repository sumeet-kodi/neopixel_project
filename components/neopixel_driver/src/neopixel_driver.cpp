#include "neopixel_driver.hpp"  // Matching header

namespace driver {
namespace {

// Dims one color channel (0-255) by master brightness (0-255)
uint8_t scale_channel(uint8_t channel, uint8_t brightness) {
    return static_cast<uint8_t>((channel * brightness) / 255);
}

}  // namespace

NeopixelDriver::NeopixelDriver(hal::NeopixelHal& hal, size_t led_count)
    : hal_(hal), led_count_(led_count) {}

hal::Status NeopixelDriver::init() {
    if (led_count_ == 0) {
        return hal::Status::kInvalidArg;
    }

    pixels_.assign(led_count_, RgbColor{});  // Allocate RGB canvas (all off)
    grb_buffer_.assign(led_count_ * 3, 0);   // 3 bytes per LED for HAL
    return hal_.init();                      // Initialize Layer 1 (HAL)
}

size_t NeopixelDriver::led_count() const {
    return led_count_;
}

void NeopixelDriver::set_brightness(uint8_t brightness) {
    brightness_ = brightness;
}

void NeopixelDriver::set_pixel(size_t index, RgbColor color) {
    if (index < pixels_.size()) {
        pixels_[index] = color;  // Safely ignore out-of-range index
    }
}

void NeopixelDriver::fill(RgbColor color) {
    for (RgbColor& pixel : pixels_) {
        pixel = color;  // Paint every LED the same color
    }
}

void NeopixelDriver::clear() {
    fill(RgbColor{});  // Fill with black (0, 0, 0)
}

hal::Status NeopixelDriver::show() {
    if (grb_buffer_.empty()) {
        return hal::Status::kNotInitialized;
    }

    for (size_t i = 0; i < pixels_.size(); ++i) {
        const size_t base = i * 3;
        grb_buffer_[base + 0] = scale_channel(pixels_[i].g, brightness_);  // Green first
        grb_buffer_[base + 1] = scale_channel(pixels_[i].r, brightness_);  // Red second
        grb_buffer_[base + 2] = scale_channel(pixels_[i].b, brightness_);  // Blue third
    }

    return hal_.transmit(grb_buffer_.data(), grb_buffer_.size());
}

}  
