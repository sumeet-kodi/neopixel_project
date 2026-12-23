#pragma once

#include <cstddef>
#include <cstdint>

struct rmt_channel_t;
struct rmt_encoder_t;

namespace hal {

/// Status codes returned by HAL and Driver operations.
enum class Status {
    kOk = 0,          ///< Operation succeeded.
    kInvalidArg,      ///< Invalid pin, count, null pointer, or zero byte count.
    kNotInitialized,  ///< Operation called before init() succeeded.
    kHardwareError,   ///< Underlying RMT peripheral setup, transmit, or wait failed.
};

/// Abstract byte-transmission boundary for addressable LED strips.
/// Thread-safety: implementations are not required to be thread-safe; serialize externally.
class IPixelTransmitter {
public:
    virtual ~IPixelTransmitter() = default;

    /// Initializes the underlying transmission hardware. Safe to call repeatedly once ready.
    virtual Status init() = 0;

    /// Transmits `count` bytes in wire order (GRB) and latches the frame.
    /// Precondition: `grb_bytes != nullptr` and `count > 0`.
    virtual Status transmit(const uint8_t* grb_bytes, size_t count) = 0;
};

/// ESP32-S3 RMT TX hardware implementation of IPixelTransmitter for WS2812B LEDs.
/// Ownership: exclusive single-owner of `gpio_pin`; non-copyable; RAII destructor releases RMT.
/// Thread-safety: not thread-safe; callers must synchronize concurrent access externally.
class NeopixelHal final : public IPixelTransmitter {
public:
    /// Constructs a HAL instance bound to `gpio_pin` (does not touch hardware until init()).
    explicit NeopixelHal(int gpio_pin);

    /// Releases any allocated RMT encoder and TX channel via deinit().
    ~NeopixelHal() override;

    NeopixelHal(const NeopixelHal&) = delete;
    NeopixelHal& operator=(const NeopixelHal&) = delete;

    /// Allocates and enables the RMT TX channel and WS2812B bytes encoder (10 MHz resolution).
    /// Returns Status::kInvalidArg if `gpio_pin` is out of range, Status::kHardwareError on RMT
    /// failure.
    Status init() override;

    /// Sends `count` raw GRB bytes over GPIO and holds the line LOW >= 50 us to latch.
    /// Returns Status::kNotInitialized before init(), Status::kInvalidArg if null/empty.
    Status transmit(const uint8_t* grb_bytes, size_t count) override;

private:
    void deinit();

    int gpio_pin_;
    rmt_channel_t* channel_{nullptr};
    rmt_encoder_t* encoder_{nullptr};
    bool enabled_{false};
};

}  // namespace hal
