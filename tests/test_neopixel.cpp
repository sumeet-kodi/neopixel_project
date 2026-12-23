#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <thread>
#include <vector>

#include "animations.hpp"
#include "neopixel_driver.hpp"
#include "neopixel_hal.hpp"

namespace {

class FakeTransmitter final : public hal::IPixelTransmitter {
public:
    hal::Status init() override {
        ++init_calls;
        if (init_status != hal::Status::kOk) {
            return init_status;
        }
        initialized = true;
        return hal::Status::kOk;
    }

    hal::Status transmit(const uint8_t* grb_bytes, size_t count) override {
        ++transmit_calls;
        if (transmit_status != hal::Status::kOk) {
            return transmit_status;
        }
        if (!initialized) {
            return hal::Status::kNotInitialized;
        }
        if (grb_bytes == nullptr || count == 0) {
            return hal::Status::kInvalidArg;
        }
        last_frame.assign(grb_bytes, grb_bytes + count);
        return hal::Status::kOk;
    }

    hal::Status init_status{hal::Status::kOk};
    hal::Status transmit_status{hal::Status::kOk};
    bool initialized{false};
    int init_calls{0};
    int transmit_calls{0};
    std::vector<uint8_t> last_frame;
};

void test_driver_invalid_and_uninitialized() {
    FakeTransmitter fake;

    driver::NeopixelDriver zero_strip(fake, 0);
    assert(zero_strip.init() == hal::Status::kInvalidArg);
    assert(zero_strip.show() == hal::Status::kNotInitialized);
    assert(fake.init_calls == 0);

    const size_t overflow_count = (std::numeric_limits<size_t>::max() / 3U) + 1U;
    driver::NeopixelDriver huge_strip(fake, overflow_count);
    assert(huge_strip.init() == hal::Status::kInvalidArg);
    assert(fake.init_calls == 0);

    driver::NeopixelDriver uninit_strip(fake, 4);
    assert(uninit_strip.show() == hal::Status::kNotInitialized);
}

void test_driver_rgb_to_grb_and_brightness() {
    FakeTransmitter fake;
    driver::NeopixelDriver strip(fake, 3);
    assert(strip.init() == hal::Status::kOk);
    assert(strip.led_count() == 3);

    strip.set_pixel(0, {200, 100, 50});
    strip.set_pixel(1, {0, 255, 0});
    strip.set_pixel(2, {0, 0, 255});
    strip.set_pixel(3, {255, 255, 255});  // Out-of-bounds must be ignored safely
    assert(strip.show() == hal::Status::kOk);

    assert(fake.last_frame.size() == 9);
    // LED 0: G=100, R=200, B=50
    assert(fake.last_frame[0] == 100);
    assert(fake.last_frame[1] == 200);
    assert(fake.last_frame[2] == 50);
    // LED 1: G=255, R=0, B=0
    assert(fake.last_frame[3] == 255);
    assert(fake.last_frame[4] == 0);
    assert(fake.last_frame[5] == 0);
    // LED 2: G=0, R=0, B=255
    assert(fake.last_frame[6] == 0);
    assert(fake.last_frame[7] == 0);
    assert(fake.last_frame[8] == 255);

    // Dimming to 128 (~50%) must preserve original canvas colors when raised back to 255.
    strip.set_brightness(128);
    assert(strip.show() == hal::Status::kOk);
    assert(fake.last_frame[0] == (100 * 128) / 255);
    assert(fake.last_frame[1] == (200 * 128) / 255);
    assert(fake.last_frame[2] == (50 * 128) / 255);

    strip.set_brightness(255);
    assert(strip.show() == hal::Status::kOk);
    assert(fake.last_frame[0] == 100);
    assert(fake.last_frame[1] == 200);
    assert(fake.last_frame[2] == 50);

    strip.clear();
    assert(strip.show() == hal::Status::kOk);
    for (uint8_t byte : fake.last_frame) {
        assert(byte == 0);
    }
}

void test_driver_error_propagation() {
    FakeTransmitter fake;
    fake.init_status = hal::Status::kHardwareError;
    driver::NeopixelDriver strip(fake, 2);
    assert(strip.init() == hal::Status::kHardwareError);

    fake.init_status = hal::Status::kOk;
    assert(strip.init() == hal::Status::kOk);

    fake.transmit_status = hal::Status::kHardwareError;
    assert(strip.show() == hal::Status::kHardwareError);
}

void test_animations_and_zero_led_guard() {
    FakeTransmitter fake;

    // Zero-LED safety check (must not divide by zero).
    driver::NeopixelDriver empty_strip(fake, 0);
    app::anim_breathe(empty_strip, 0);
    app::anim_chase(empty_strip, 5);
    app::anim_alternate(empty_strip, 5);
    app::anim_wipe(empty_strip, 5);

    // 4-LED behavioral verification.
    driver::NeopixelDriver strip(fake, 4);
    assert(strip.init() == hal::Status::kOk);

    // Breathe: step 0 -> 0, step 49 -> 245, step 50 -> 245, step 99 -> 0
    app::anim_breathe(strip, 0);
    assert(strip.show() == hal::Status::kOk);
    assert(fake.last_frame[0] == 0 && fake.last_frame[1] == 0 && fake.last_frame[2] == 0);

    app::anim_breathe(strip, 49);
    assert(strip.show() == hal::Status::kOk);
    assert(fake.last_frame[0] == 245 && fake.last_frame[1] == 0 && fake.last_frame[2] == 245);

    app::anim_breathe(strip, 50);
    assert(strip.show() == hal::Status::kOk);
    assert(fake.last_frame[0] == 245 && fake.last_frame[1] == 0 && fake.last_frame[2] == 245);

    // Chase: wraps around 4 LEDs and clears previous dot.
    app::anim_chase(strip, 0);
    assert(strip.show() == hal::Status::kOk);
    assert(fake.last_frame[1] == 255);  // LED 0 Red=255
    assert(fake.last_frame[4] == 0);    // LED 1 off

    app::anim_chase(strip, 5);  // 5 % 4 == 1
    assert(strip.show() == hal::Status::kOk);
    assert(fake.last_frame[1] == 0);    // LED 0 cleared
    assert(fake.last_frame[4] == 255);  // LED 1 Red=255

    // Alternate: flips between step 0..7 and step 8..15.
    app::anim_alternate(strip, 0);
    assert(strip.show() == hal::Status::kOk);
    const uint8_t led0_blue_b = fake.last_frame[2];
    app::anim_alternate(strip, 8);
    assert(strip.show() == hal::Status::kOk);
    assert(fake.last_frame[2] != led0_blue_b);

    // Wipe: fills progressively and clears on wrap to 0.
    app::anim_wipe(strip, 0);
    assert(strip.show() == hal::Status::kOk);
    assert(fake.last_frame[1] == 255 && fake.last_frame[4] == 0);

    app::anim_wipe(strip, 1);
    assert(strip.show() == hal::Status::kOk);
    assert(fake.last_frame[1] == 255 && fake.last_frame[4] == 255);

    app::anim_wipe(strip, 4);  // 4 % 4 == 0 -> clears LED 1..3
    assert(strip.show() == hal::Status::kOk);
    assert(fake.last_frame[1] == 255 && fake.last_frame[4] == 0);
}

void test_independent_instances_thread_safe() {
    // Verifies zero hidden global mutable state when two isolated driver instances run
    // concurrently.
    auto run_strip = [](uint8_t brightness, uint32_t steps) {
        FakeTransmitter fake;
        driver::NeopixelDriver strip(fake, 8);
        assert(strip.init() == hal::Status::kOk);
        strip.set_brightness(brightness);
        for (uint32_t s = 0; s < steps; ++s) {
            app::anim_breathe(strip, s);
            assert(strip.show() == hal::Status::kOk);
            assert(fake.last_frame.size() == 24);
        }
    };

    std::thread t1(run_strip, 80, 120);
    std::thread t2(run_strip, 200, 120);
    t1.join();
    t2.join();
}

void test_driver_clears_leds_on_destruction() {
    FakeTransmitter fake;
    {
        driver::NeopixelDriver strip(fake, 2);
        assert(strip.init() == hal::Status::kOk);
        strip.fill({120, 40, 200});
        assert(strip.show() == hal::Status::kOk);
        assert(fake.last_frame[0] == 40 && fake.last_frame[1] == 120 && fake.last_frame[2] == 200);
    }
    // Destructor must transmit one final {0, 0, 0} frame to turn all LEDs off.
    assert(fake.transmit_calls == 2);
    assert(fake.last_frame.size() == 6);
    for (uint8_t byte : fake.last_frame) {
        assert(byte == 0);
    }

    // Uninitialized or failed-init strips must not transmit on destruction.
    FakeTransmitter unused_fake;
    { driver::NeopixelDriver uninit_strip(unused_fake, 2); }
    unused_fake.init_status = hal::Status::kHardwareError;
    {
        driver::NeopixelDriver failed_strip(unused_fake, 2);
        assert(failed_strip.init() == hal::Status::kHardwareError);
    }
    assert(unused_fake.transmit_calls == 0);
}

}  // namespace

int main() {
    test_driver_invalid_and_uninitialized();
    test_driver_rgb_to_grb_and_brightness();
    test_driver_error_propagation();
    test_animations_and_zero_led_guard();
    test_independent_instances_thread_safe();
    test_driver_clears_leds_on_destruction();
    std::cout << "All neopixel host unit tests passed.\n";
    return 0;
}
