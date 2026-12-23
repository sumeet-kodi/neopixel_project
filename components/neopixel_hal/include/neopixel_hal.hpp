#pragma once  // Include this header only once

#include "driver/rmt_encoder.h"  // Converts bytes into RMT 0/1 pulses
#include "driver/rmt_tx.h"       // Its there to create transmit chnnel
#include "esp_log.h"             // bascially we see the output from esp32 thru this command
#include "esp_rom_sys.h"         // gives us to use delay
#include "hal/gpio_types.h"      // to input gpio used and no of max gpio
#include "soc/soc_caps.h"        // tell me chip limits like pin 48 has pwm

#include <cstddef>  // we use it for counting
#include <cstdint>  // gives 0 to 255 range

namespace hal {

enum class Status {
    kOk = 0,          // Success
    kInvalidArg,      // wrong pin
    kNotInitialized,  // infroms if we wanted to do work before init
    kHardwareError,   // if RMT has any error
};

class NeopixelHal {
public:
    explicit NeopixelHal(int gpio_pin);  // Save target GPIO pin
    ~NeopixelHal();                      //makes sure eveything is clear before it is destroyed

    NeopixelHal(const NeopixelHal&) = delete;             // one owner shuld only have one pin
    NeopixelHal& operator=(const NeopixelHal&) = delete; // make sure one thing has only one obj

    Status init();                                            // Start RMT hardware
    Status transmit(const uint8_t* grb_bytes, size_t count);  // Send GRB bytes (3 bytes per LED)

private:
    void deinit();  // Release RMT resources

    int gpio_pin_;                     // NeoPixel data pin
    rmt_channel_t* channel_{nullptr};  // RMT TX channel handle
    rmt_encoder_t* encoder_{nullptr};  // Byte-to-pulse encoder
    bool enabled_{false};              // True once hardware is ready
};

}  // 
