#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "neopixel_hal.hpp"

namespace driver {

/// Logical pixel color in RGB order, each channel in [0, 255].
struct RgbColor {
    uint8_t r{0};
    uint8_t g{0};
    uint8_t b{0};
};

/// Buffered addressable LED strip driver managing brightness scaling and RGB-to-GRB packing.
/// Lifetime: the borrowed `hal` reference MUST outlive this NeopixelDriver instance.
/// Thread-safety: not thread-safe; synchronize concurrent paint/show calls externally.
/// Allocation budget: heap buffers are allocated once in init(); show() performs zero allocations.
class NeopixelDriver {
public:
    /// Binds this driver to an external transmitter interface `hal` and `led_count` LEDs.
    NeopixelDriver(hal::IPixelTransmitter& hal, size_t led_count);

    /// Clears all LEDs to black {0, 0, 0} and transmits if initialized (no-op otherwise).
    ~NeopixelDriver();

    NeopixelDriver(const NeopixelDriver&) = delete;
    NeopixelDriver& operator=(const NeopixelDriver&) = delete;

    /// Allocates internal RGB and GRB buffers and initializes the underlying HAL transmitter.
    /// Returns Status::kInvalidArg if `led_count == 0` or `led_count * 3` overflows `size_t`.
    hal::Status init();

    /// Returns the configured LED count (0 until validated, or configured count).
    size_t led_count() const;

    /// Sets global brightness scale factor in [0, 255] applied during show().
    void set_brightness(uint8_t brightness);

    /// Sets LED at `index` in the RGB canvas; indices >= led_count() are safely ignored.
    void set_pixel(size_t index, RgbColor color);

    /// Fills the entire RGB canvas with `color`.
    void fill(RgbColor color);

    /// Clears the entire RGB canvas to black {0, 0, 0}.
    void clear();

    /// Scales the RGB canvas by brightness, packs into GRB wire order, and transmits via HAL.
    /// Returns Status::kNotInitialized if called before init() succeeds.
    hal::Status show();

private:
    static constexpr uint8_t kMaxBrightness = 255;

    hal::IPixelTransmitter& hal_;
    size_t led_count_;
    uint8_t brightness_{kMaxBrightness};
    bool initialized_{false};
    std::vector<RgbColor> pixels_;
    std::vector<uint8_t> grb_buffer_;
};

}  // namespace driver
