#include "neopixel_driver.hpp"

#include <limits>

namespace driver {
namespace {

constexpr size_t kBytesPerPixel = 3;
constexpr uint8_t kMaxChannelValue = 255;

uint8_t scale_channel(uint8_t channel, uint8_t brightness) {
    return static_cast<uint8_t>((static_cast<uint32_t>(channel) * brightness) / kMaxChannelValue);
}

}  // namespace

NeopixelDriver::NeopixelDriver(hal::IPixelTransmitter& hal, size_t led_count)
    : hal_(hal), led_count_(led_count) {}

NeopixelDriver::~NeopixelDriver() {
    if (initialized_) {
        clear();
        (void)show();
        initialized_ = false;
    }
}

hal::Status NeopixelDriver::init() {
    if (initialized_) {
        return hal::Status::kOk;
    }

    if (led_count_ == 0 || led_count_ > (std::numeric_limits<size_t>::max() / kBytesPerPixel)) {
        return hal::Status::kInvalidArg;
    }

    pixels_.assign(led_count_, RgbColor{});
    grb_buffer_.assign(led_count_ * kBytesPerPixel, 0);

    const hal::Status status = hal_.init();
    if (status != hal::Status::kOk) {
        pixels_.clear();
        grb_buffer_.clear();
        return status;
    }

    initialized_ = true;
    return hal::Status::kOk;
}

size_t NeopixelDriver::led_count() const {
    return led_count_;
}

void NeopixelDriver::set_brightness(uint8_t brightness) {
    brightness_ = brightness;
}

void NeopixelDriver::set_pixel(size_t index, RgbColor color) {
    if (index < pixels_.size()) {
        pixels_[index] = color;
    }
}

void NeopixelDriver::fill(RgbColor color) {
    for (RgbColor& pixel : pixels_) {
        pixel = color;
    }
}

void NeopixelDriver::clear() {
    fill(RgbColor{});
}

hal::Status NeopixelDriver::show() {
    if (!initialized_) {
        return hal::Status::kNotInitialized;
    }

    for (size_t i = 0; i < pixels_.size(); ++i) {
        const size_t base = i * kBytesPerPixel;
        grb_buffer_[base + 0] = scale_channel(pixels_[i].g, brightness_);
        grb_buffer_[base + 1] = scale_channel(pixels_[i].r, brightness_);
        grb_buffer_[base + 2] = scale_channel(pixels_[i].b, brightness_);
    }

    return hal_.transmit(grb_buffer_.data(), grb_buffer_.size());
}

}  // namespace driver
