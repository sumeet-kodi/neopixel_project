// ============================================================================
// SECTION 1: Header Include
// ============================================================================
// All required ESP-IDF headers are brought in through neopixel_hal.hpp.
#include "neopixel_hal.hpp"

//exatraxt from  neopixel_hal.hpp
namespace hal {

// private section.
namespace {

// call header
constexpr const char* kLogTag = "hal_neopixel";

// set clock speed to 10khz so 0.1 ticks
constexpr uint32_t kRmtResolutionHz = 10'000'000;

// wait 100ms to send
constexpr int kTransmitTimeoutMs = 100;

// this will be default for low signal since neopixel requies <50us
constexpr uint32_t kResetLatchUs = 60;

}  

NeopixelHal::NeopixelHal(int gpio_pin) : gpio_pin_(gpio_pin) {} //see if init is called

NeopixelHal::~NeopixelHal() {
    deinit();
}// makes sure everyhting closes at the end

// ============================================================================
// SECTION 4: Hardware Initialization (init)
// ============================================================================
Status NeopixelHal::init() {
    // If init is okay called kok or  0 is thie deafult in kok
    if (enabled_) {
        return Status::kOk;
    }

    // reject -ve or unbelievable pin numbers
    if (gpio_pin_ < 0 || gpio_pin_ >= GPIO_NUM_MAX) {
        ESP_LOGE(kLogTag, "Invalid GPIO pin: %d", gpio_pin_);
        return Status::kInvalidArg;
    }

    // make RMT TX channel on the gpio pin
    rmt_tx_channel_config_t tx_config{};  // zero-fill form
    tx_config.gpio_num = static_cast<gpio_num_t>(gpio_pin_);  // target pin
    tx_config.clk_src = RMT_CLK_SRC_DEFAULT;                  // default clock
    tx_config.resolution_hz = kRmtResolutionHz;               // 0.1 us per tick
    tx_config.mem_block_symbols = SOC_RMT_MEM_WORDS_PER_CHANNEL;  // 48 symbols on S3
    tx_config.trans_queue_depth = 4;                          // max 4 queued sends

    // create channel, clean up if it fails
    if (rmt_new_tx_channel(&tx_config, &channel_) != ESP_OK) {
        ESP_LOGE(kLogTag, "Failed to create RMT TX channel");
        deinit();
        return Status::kHardwareError;
    }

    // teach RMT how long a 0 bit and 1 bit pulse last (1 tick = 0.1 us)
    rmt_bytes_encoder_config_t encoder_config{};
    encoder_config.bit0.level0 = 1;      // 0 bit: HIGH for 0.4 us
    encoder_config.bit0.duration0 = 4;
    encoder_config.bit0.level1 = 0;      // then LOW for 0.8 us
    encoder_config.bit0.duration1 = 8;

    encoder_config.bit1.level0 = 1;      // 1 bit: HIGH for 0.8 us
    encoder_config.bit1.duration0 = 8;
    encoder_config.bit1.level1 = 0;      // then LOW for 0.4 us
    encoder_config.bit1.duration1 = 4;

    encoder_config.flags.msb_first = 1;  // send leftmost bit first

    // create encoder, clean up channel if it fails
    if (rmt_new_bytes_encoder(&encoder_config, &encoder_) != ESP_OK) {
        ESP_LOGE(kLogTag, "Failed to create RMT encoder");
        deinit();
        return Status::kHardwareError;
    }

    // turn RMT channel on
    if (rmt_enable(channel_) != ESP_OK) {
        ESP_LOGE(kLogTag, "Failed to enable RMT channel");
        deinit();
        return Status::kHardwareError;
    }

    enabled_ = true;  // hardware ready
    ESP_LOGI(kLogTag, "NeoPixel HAL ready on GPIO %d", gpio_pin_);
    return Status::kOk;
}

Status NeopixelHal::transmit(const uint8_t* grb_bytes, size_t count) {
    // stop if init() did not run yet
    if (!enabled_) {
        return Status::kNotInitialized;
    }

    // stop if buffer is empty or null
    if (grb_bytes == nullptr || count == 0) {
        return Status::kInvalidArg;
    }

    // send once and keep wire LOW at end
    rmt_transmit_config_t tx_cfg{};
    tx_cfg.loop_count = 0;
    tx_cfg.flags.eot_level = 0;

    // hand bytes to RMT hardware
    if (rmt_transmit(channel_, encoder_, grb_bytes, count, &tx_cfg) != ESP_OK) {
        ESP_LOGE(kLogTag, "RMT transmit failed");
        return Status::kHardwareError;
    }

    // wait until all bits leave the pin
    if (rmt_tx_wait_all_done(channel_, kTransmitTimeoutMs) != ESP_OK) {
        ESP_LOGE(kLogTag, "RMT transmit timed out");
        return Status::kHardwareError;
    }

    // hold LOW for 60 us so LEDs lock in new colors
    esp_rom_delay_us(kResetLatchUs);
    return Status::kOk;
}

// turn off and free RMT resources in reverse order
void NeopixelHal::deinit() {
    if (enabled_ && channel_ != nullptr) {
        rmt_disable(channel_);  // stop RMT first
        enabled_ = false;
    }
    if (encoder_ != nullptr) {
        rmt_del_encoder(encoder_);  // free encoder
        encoder_ = nullptr;
    }
    if (channel_ != nullptr) {
        rmt_del_channel(channel_);  // free channel
        channel_ = nullptr;
    }
}

}  // namespace hal
