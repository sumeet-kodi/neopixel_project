# Architecture, Files & Function Reference

- **Status:** Active reference (v2 — Ogmen C++17 hardened)
- **Primary objective:** Explain every file, layer, class, and function in the NeoPixel project along with its API contracts and safety invariants.
- **Implementation status:** Verified against `neopixel_github` (`v2-ogmen` / ESP-IDF `v5.3.3` on `esp32s3`) and host CTest suite (`ASan`/`UBSan`/`TSan`).

---

## 1. Plain-English Overview & Glossary

This firmware drives **64 WS2812B ("NeoPixel") RGB LEDs** connected to **GPIO 48** on an **ESP32-S3**. Instead of mixing animation math, pixel buffers, and ESP32 hardware registers into one messy file, the code is split into **4 clean layers**:

1. **Application (`main`)** — picks which animation runs and when to switch (`every 150 frames × 30 ms = 4.5 s`).
2. **Animations (`neopixel_animations`)** — computes what color each LED should be for a given `step` number.
3. **Driver (`neopixel_driver`)** — stores the RGB canvas, applies brightness scaling, packs RGB into WS2812B's **GRB** byte order, and validates strip bounds.
4. **HAL (`neopixel_hal`)** — talks to the ESP32-S3 **RMT** peripheral to generate nanosecond-accurate pulses on GPIO 48 (or gets swapped out for `FakeTransmitter` in host unit tests).

### Key Terms

| Term | Plain-English Meaning |
| :--- | :--- |
| **HAL** | Hardware Abstraction Layer — hides ESP32-specific register/driver calls behind `hal::IPixelTransmitter`. |
| **RMT** | Remote Control Transceiver — ESP32 hardware peripheral that sends timed high/low pulses without CPU bit-banging. |
| **GRB** | Green-Red-Blue — the wire byte order WS2812B LEDs expect (unlike standard RGB in memory). |
| **Reset Latch** | Holding the data wire LOW for `>= 50 us` (`60 us` here) so all 64 LEDs lock in and display the new frame together. |
| **RAII** | Resource Acquisition Is Initialization — tying resource cleanup to an object's destructor (`~NeopixelHal()`) so nothing leaks. |
| **ASan / UBSan / TSan** | Host compiler sanitizers that detect out-of-bounds memory (`ASan`), undefined behavior (`UBSan`), and thread data races (`TSan`). |

---

## 2. File & Component Map

| File | Layer / Role | Runs On |
| :--- | :--- | :--- |
| [CMakeLists.txt](../CMakeLists.txt) | Top-level ESP-IDF project definition (`neopixel_project_ogmen`). | ESP-IDF build |
| [main/include/main.hpp](../main/include/main.hpp) | App-level compile-time constants (`kLedPin`, `kLedCount`, `kFrameDelay`) and `AnimationEntry`. | ESP32-S3 |
| [main/src/main.cpp](../main/src/main.cpp) | `app_main()` loop, animation scheduler, error checks, frame timing & stack telemetry. | ESP32-S3 |
| [main/CMakeLists.txt](../main/CMakeLists.txt) | Registers `main` component with `cxx_std_17`, `-Wall -Wextra -Werror`, and `PRIV_REQUIRES esp_timer`. | ESP-IDF build |
| [components/neopixel_animations/include/animations.hpp](../components/neopixel_animations/include/animations.hpp) | Public declarations and contracts for the 4 animations. | ESP32-S3 & PC tests |
| [components/neopixel_animations/src/animations.cpp](../components/neopixel_animations/src/animations.cpp) | Stateless animation frame math (`anim_breathe`, `anim_chase`, `anim_alternate`, `anim_wipe`). | ESP32-S3 & PC tests |
| [components/neopixel_driver/include/neopixel_driver.hpp](../components/neopixel_driver/include/neopixel_driver.hpp) | `driver::RgbColor` and `driver::NeopixelDriver` class & lifetime/allocation contracts. | ESP32-S3 & PC tests |
| [components/neopixel_driver/src/neopixel_driver.cpp](../components/neopixel_driver/src/neopixel_driver.cpp) | Overflow guard, brightness scaling, RGB→GRB packing, HAL forwarding. | ESP32-S3 & PC tests |
| [components/neopixel_hal/include/neopixel_hal.hpp](../components/neopixel_hal/include/neopixel_hal.hpp) | `hal::Status`, `hal::IPixelTransmitter` interface, `hal::NeopixelHal` declaration (no ESP-IDF header leaks). | ESP32-S3 & PC tests |
| [components/neopixel_hal/src/neopixel_hal.cpp](../components/neopixel_hal/src/neopixel_hal.cpp) | ESP32-S3 RMT channel + 10 MHz WS2812B bytes encoder + RAII `deinit()`. | ESP32-S3 |
| [components/neopixel_hal/CMakeLists.txt](../components/neopixel_hal/CMakeLists.txt) | Links `esp_driver_rmt` via `PRIV_REQUIRES` so RMT types never leak upward. | ESP-IDF build |
| [tests/CMakeLists.txt](../tests/CMakeLists.txt) | Standalone host C++17 CMake test build supporting `ENABLE_SANITIZERS` and `ENABLE_TSAN`. | Your Linux PC |
| [tests/test_neopixel.cpp](../tests/test_neopixel.cpp) | `FakeTransmitter` mock + 5 unit test functions covering boundaries, errors, animations, threads. | Your Linux PC |
| [.clang-format](../.clang-format) | Code formatting standard (4 spaces, no tabs, `<= 100` columns). | Dev tooling |
| [.github/workflows/ci.yml](../.github/workflows/ci.yml) | GitHub Actions workflow running `ASan`/`UBSan`, `TSan`, and ESP-IDF `v5.3.3` builds. | GitHub Actions |

---

## 3. Layer Architecture & Data Flow

```mermaid
flowchart TD
    Main["main/src/main.cpp<br/>app_main() loop (30 ms / frame)"]
    Anim["neopixel_animations<br/>anim_breathe / anim_chase / anim_alternate / anim_wipe"]
    Driver["neopixel_driver<br/>NeopixelDriver (RGB canvas -> brightness -> GRB buffer)"]
    Iface["hal::IPixelTransmitter<br/>Abstract interface (init, transmit)"]
    HalESP["hal::NeopixelHal (ESP32-S3)<br/>RMT TX 10 MHz + 60 us reset latch -> GPIO 48"]
    HalFake["FakeTransmitter (PC Host Tests)<br/>Captures GRB bytes + injects faults"]

    Main -->|"Calls kAnimations[i].run(strip, step)"| Anim
    Anim -->|"set_pixel / fill / clear"| Driver
    Main -->|"strip.show()"| Driver
    Driver -->|"hal_.transmit(grb_bytes, count)"| Iface
    Iface -->|"Production firmware"| HalESP
    Iface -->|"ctest unit tests"| HalFake
```

---

## 4. Detailed Layer-by-Layer Function Documentation

### Layer 1: HAL (`components/neopixel_hal`)

#### `hal::Status`
- `kOk (0)` — operation succeeded.
- `kInvalidArg` — invalid GPIO pin, `led_count == 0`, integer overflow, `nullptr`, or `count == 0`.
- `kNotInitialized` — `transmit()` or `show()` called before `init()` succeeded.
- `kHardwareError` — underlying ESP-IDF `rmt_new_tx_channel`, `rmt_new_bytes_encoder`, `rmt_enable`, `rmt_transmit`, or `rmt_tx_wait_all_done` failed/timed out.

#### `hal::IPixelTransmitter`
- Abstract interface (`init()`, `transmit(const uint8_t* grb_bytes, size_t count)`).
- **Why it exists:** Decouples `NeopixelDriver` from ESP32-S3 hardware so driver and animation logic can be unit-tested on Linux with `FakeTransmitter`.
- **Thread-safety contract:** Implementations are not required to be thread-safe; serialize concurrent access externally.

#### `hal::NeopixelHal`
- **Header hygiene:** Forward-declares `struct rmt_channel_t;` and `struct rmt_encoder_t;` in `neopixel_hal.hpp`, keeping all `driver/rmt_*.h` headers private to `neopixel_hal.cpp`.
- **Ownership:** Non-copyable (`= delete` on copy constructor and copy assignment). Sole owner of the RMT channel and encoder handles.
- **`NeopixelHal(int gpio_pin)`**: Stores `gpio_pin_` without touching hardware.
- **`~NeopixelHal()`**: Calls `deinit()` automatically (RAII cleanup).
- **`init()`**:
  1. Returns `Status::kOk` immediately if already `enabled_` (idempotent).
  2. Validates `0 <= gpio_pin_ < GPIO_NUM_MAX`; otherwise logs error and returns `Status::kInvalidArg`.
  3. Creates RMT TX channel at `kRmtResolutionHz = 10'000'000` Hz (`0.1 us` per tick), `mem_block_symbols = SOC_RMT_MEM_WORDS_PER_CHANNEL`, `trans_queue_depth = 4`.
  4. Configures WS2812B MSB-first bytes encoder:
     - Bit `0`: HIGH `4` ticks (`0.4 us`), LOW `8` ticks (`0.8 us`)
     - Bit `1`: HIGH `8` ticks (`0.8 us`), LOW `4` ticks (`0.4 us`)
  5. Enables channel and sets `enabled_ = true`. On any RMT error, calls `deinit()` and returns `Status::kHardwareError`.
- **`transmit(const uint8_t* grb_bytes, size_t count)`**:
  1. Returns `Status::kNotInitialized` if `!enabled_`.
  2. Returns `Status::kInvalidArg` if `grb_bytes == nullptr || count == 0`.
  3. Queues `rmt_transmit(..., loop_count=0, eot_level=0)`, blocks up to `kTransmitTimeout` (`100 ms`) via `rmt_tx_wait_all_done()`, then holds the line LOW for `kResetLatch` (`60 us`) with `esp_rom_delay_us()` so the LEDs latch.
- **`deinit()`** *(private)*: Disables channel if enabled, deletes encoder (`rmt_del_encoder`), deletes channel (`rmt_del_channel`), and resets handles to `nullptr`.

---

### Layer 2: Driver (`components/neopixel_driver`)

#### `driver::RgbColor`
- Plain struct `{ uint8_t r{0}; uint8_t g{0}; uint8_t b{0}; }`, each channel in `[0, 255]`.

#### `driver::NeopixelDriver`
- **Lifetime contract:** Stores a reference `hal::IPixelTransmitter& hal_`. The caller **must** ensure the `hal` object outlives `NeopixelDriver`.
- **Allocation contract:** `pixels_` (`std::vector<RgbColor>`) and `grb_buffer_` (`std::vector<uint8_t>`) are sized **once** in `init()`. `show()` does zero heap allocations.
- **`NeopixelDriver(hal::IPixelTransmitter& hal, size_t led_count)`**: Stores `hal_` and `led_count_`; `brightness_` defaults to `kMaxBrightness` (`255`). Non-copyable (`= delete`).
- **`~NeopixelDriver()`**: If `initialized_` is true, calls `clear()` + `show()` to turn all LEDs off (`{0, 0, 0}`) before `~NeopixelHal()` releases the RMT pin (no-op if uninitialized).
- **`init()`**:
  - Returns `hal::Status::kOk` immediately if already `initialized_`.
  - **Overflow & zero guard:** Rejects `led_count_ == 0` or `led_count_ > std::numeric_limits<size_t>::max() / kBytesPerPixel` (`kBytesPerPixel = 3`), returning `hal::Status::kInvalidArg` before multiplying.
  - Allocates `pixels_` (`led_count_` elements) and `grb_buffer_` (`led_count_ * 3` bytes), calls `hal_.init()`, clears buffers if HAL fails, and sets `initialized_ = true` only on `Status::kOk`.
- **`led_count()`**: Returns configured `led_count_`.
- **`set_brightness(uint8_t brightness)`**: Sets global scale `[0, 255]` applied non-destructively inside `show()`.
- **`set_pixel(size_t index, RgbColor color)`**: Writes `pixels_[index] = color` if `index < pixels_.size()`; silently ignores out-of-range indices.
- **`fill(RgbColor color)`**: Sets every pixel in `pixels_` to `color`.
- **`clear()`**: Calls `fill(RgbColor{})` (all black `{0, 0, 0}`).
- **`show()`**:
  1. Returns `hal::Status::kNotInitialized` if `!initialized_`.
  2. Packs each pixel `i` at `base = i * 3` in **GRB** order (`[base+0] = g`, `[base+1] = r`, `[base+2] = b`), scaling each channel via `(channel * brightness_) / 255` in `uint32_t` arithmetic to avoid 8-bit overflow.
  3. Calls `hal_.transmit(grb_buffer_.data(), grb_buffer_.size())`.

---

### Layer 3: Animations (`components/neopixel_animations`)

All animations are **pure stateless functions** of `(strip, step)`: they only update the RGB canvas in RAM and leave `strip.show()` to the caller. Each starts by checking `if (strip.led_count() == 0) return;` (for index-modulo functions) to prevent divide-by-zero faults.

- **`anim_breathe(strip, step)`**: Cyan (`{0, level, level}`) pulse over a `kBreathePeriodFrames = 100` frame cycle (`0 -> 49` ramps `0..245` by `+5` per frame; `50 -> 99` ramps `245..0` by `-5`).
- **`anim_chase(strip, step)`**: Clears strip and lights 1 Orange (`{255, 80, 0}`) dot at `step % count`.
- **`anim_alternate(strip, step)`**: Flips parity every `kAlternateHoldFrames = 8` frames (`(step / 8) % 2 == 0`), alternating even/odd LEDs between Blue (`{0, 80, 255}`) and Pink (`{255, 0, 120}`).
- **`anim_wipe(strip, step)`**: Progressive Pink (`{255, 0, 120}`) fill at `dot = step % count`; clears the strip when `dot == 0` so the sweep restarts cleanly.

---

### Layer 4: Application (`main`)

Configuration constants in `main/include/main.hpp`:
- `kLedPin = 48`, `kLedCount = 64`, `kBrightness = 80`, `kFrameDelay = 30 ms`, `kFramesPerAnim = 150`.

**`app_main()`** (`main/src/main.cpp`):
1. Constructs `hal::NeopixelHal hal(48)` before `driver::NeopixelDriver strip(hal, 64)` (so `strip` destroys before `hal`).
2. Calls `strip.init()` and logs + exits early if it fails.
3. Sets brightness to `80` and loops forever (`"Breathe"` → `"Chase"` → `"Alternate"` → `"Wipe"`):
   - Measures frame duration with `esp_timer_get_time()`.
   - Runs `kAnimations[anim_index].run(strip, step)` and checks `strip.show() != hal::Status::kOk` (logging any transmission error).
   - Every `150` frames (`4.5 s`), advances `anim_index`, reads `uxTaskGetStackHighWaterMark(nullptr)`, and logs frame time + free stack words via `ESP_LOGI`.
   - Sleeps `30 ms` via `vTaskDelay(pdMS_TO_TICKS(30))`.

---

### Unit Test Suite (`tests/test_neopixel.cpp`)

`FakeTransmitter` implements `hal::IPixelTransmitter`, storing transmitted frames in `std::vector<uint8_t> last_frame` and allowing error injection via `init_status` / `transmit_status`.

| Test Function | What It Verifies |
| :--- | :--- |
| `test_driver_invalid_and_uninitialized()` | `0`-LED `init()`, `(SIZE_MAX / 3) + 1` overflow guard, `show()` before `init()`. |
| `test_driver_rgb_to_grb_and_brightness()` | RGB→GRB packing, out-of-range `set_pixel()` ignored, non-destructive brightness scaling (`128` then back to `255`), `clear()`. |
| `test_driver_error_propagation()` | `hal::Status::kHardwareError` on `init()` and `transmit()` propagates untouched through `NeopixelDriver`. |
| `test_animations_and_zero_led_guard()` | `0`-LED safety across all 4 animations + exact pixel checks for `anim_breathe`, `anim_chase`, `anim_alternate`, `anim_wipe`. |
| `test_independent_instances_thread_safe()` | Two `std::thread`s concurrently running isolated `FakeTransmitter` + `NeopixelDriver` + `anim_breathe` strips (`TSan` checks for data races). |
| `test_driver_clears_leds_on_destruction()` | Initialized strip automatically transmits `{0, 0, 0}` on destruction; uninitialized / failed-`init()` strips do not transmit. |

---

## 5. Edge-Case & Failure Matrix

| Fault / Edge Scenario | Component Guard | Observed Behavior |
| :--- | :--- | :--- |
| `led_count == 0` in `NeopixelDriver::init()` | Explicit `led_count_ == 0` check | Returns `Status::kInvalidArg`; HAL `init()` is not called. |
| `led_count * 3` overflows `size_t` | `led_count_ > SIZE_MAX / 3` check | Returns `Status::kInvalidArg`; zero invalid allocation. |
| `set_pixel(idx, ...)` with `idx >= led_count` | `if (index < pixels_.size())` | Safely ignored (no out-of-bounds write). |
| `show()` called before `init()` | `if (!initialized_)` | Returns `Status::kNotInitialized`. |
| Animation called with `led_count == 0` | `if (count == 0) return;` | Safe no-op; prevents modulo-by-zero crash. |
| Invalid GPIO pin in `NeopixelHal` | `gpio_pin_ < 0 || gpio_pin_ >= GPIO_NUM_MAX` | Logs `ESP_LOGE` and returns `Status::kInvalidArg`. |
| RMT channel/encoder setup failure mid-`init()` | Calls `deinit()` on failure paths | Partially created channel/encoder freed; returns `Status::kHardwareError`. |
| LED strip unplugged / RMT timeout (`> 100 ms`) | `rmt_tx_wait_all_done` check + `main.cpp` check | Returns `Status::kHardwareError`; `app_main` logs error and continues safely. |
