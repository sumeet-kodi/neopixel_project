#include "neopixel_hal.hpp"

#include <chrono>

#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "hal/gpio_types.h"
#include "soc/soc_caps.h"

namespace hal {
namespace {

constexpr const char* kLogTag = "hal_neopixel";
constexpr uint32_t kRmtResolutionHz = 10'000'000;  // 10 MHz -> 0.1 us per tick
constexpr std::chrono::milliseconds kTransmitTimeout{100};
constexpr std::chrono::microseconds kResetLatch{60};  // WS2812B requires > 50 us LOW

}  // namespace

NeopixelHal::NeopixelHal(int gpio_pin) : gpio_pin_(gpio_pin) {}

NeopixelHal::~NeopixelHal() {
    deinit();
}

Status NeopixelHal::init() {
    if (enabled_) {
        return Status::kOk;
    }

    if (gpio_pin_ < 0 || gpio_pin_ >= GPIO_NUM_MAX) {
        ESP_LOGE(kLogTag, "Invalid GPIO pin: %d", gpio_pin_);
        return Status::kInvalidArg;
    }

    rmt_tx_channel_config_t tx_config{};
    tx_config.gpio_num = static_cast<gpio_num_t>(gpio_pin_);
    tx_config.clk_src = RMT_CLK_SRC_DEFAULT;
    tx_config.resolution_hz = kRmtResolutionHz;
    tx_config.mem_block_symbols = SOC_RMT_MEM_WORDS_PER_CHANNEL;
    tx_config.trans_queue_depth = 4;

    if (rmt_new_tx_channel(&tx_config, &channel_) != ESP_OK) {
        ESP_LOGE(kLogTag, "Failed to create RMT TX channel");
        deinit();
        return Status::kHardwareError;
    }

    // 1 tick = 0.1 us -> 4 ticks = 0.4 us, 8 ticks = 0.8 us
    rmt_bytes_encoder_config_t encoder_config{};
    encoder_config.bit0.level0 = 1;
    encoder_config.bit0.duration0 = 4;
    encoder_config.bit0.level1 = 0;
    encoder_config.bit0.duration1 = 8;

    encoder_config.bit1.level0 = 1;
    encoder_config.bit1.duration0 = 8;
    encoder_config.bit1.level1 = 0;
    encoder_config.bit1.duration1 = 4;

    encoder_config.flags.msb_first = 1;

    if (rmt_new_bytes_encoder(&encoder_config, &encoder_) != ESP_OK) {
        ESP_LOGE(kLogTag, "Failed to create RMT encoder");
        deinit();
        return Status::kHardwareError;
    }

    if (rmt_enable(channel_) != ESP_OK) {
        ESP_LOGE(kLogTag, "Failed to enable RMT channel");
        deinit();
        return Status::kHardwareError;
    }

    enabled_ = true;
    ESP_LOGI(kLogTag, "NeoPixel HAL ready on GPIO %d", gpio_pin_);
    return Status::kOk;
}

Status NeopixelHal::transmit(const uint8_t* grb_bytes, size_t count) {
    if (!enabled_) {
        return Status::kNotInitialized;
    }

    if (grb_bytes == nullptr || count == 0) {
        return Status::kInvalidArg;
    }

    rmt_transmit_config_t tx_cfg{};
    tx_cfg.loop_count = 0;
    tx_cfg.flags.eot_level = 0;

    if (rmt_transmit(channel_, encoder_, grb_bytes, count, &tx_cfg) != ESP_OK) {
        ESP_LOGE(kLogTag, "RMT transmit failed");
        return Status::kHardwareError;
    }

    if (rmt_tx_wait_all_done(channel_, static_cast<int>(kTransmitTimeout.count())) != ESP_OK) {
        ESP_LOGE(kLogTag, "RMT transmit timed out");
        return Status::kHardwareError;
    }

    esp_rom_delay_us(static_cast<uint32_t>(kResetLatch.count()));
    return Status::kOk;
}

void NeopixelHal::deinit() {
    if (enabled_ && channel_ != nullptr) {
        rmt_disable(channel_);
        enabled_ = false;
    }
    if (encoder_ != nullptr) {
        rmt_del_encoder(encoder_);
        encoder_ = nullptr;
    }
    if (channel_ != nullptr) {
        rmt_del_channel(channel_);
        channel_ = nullptr;
    }
}

}  // namespace hal
