# Ogmen Robotics C/C++17 Standards Checklist — `neopixel_project_ogmen`

**Target:** `esp32s3` (ESP-IDF `v5.3.3`) | **Compiler:** `xtensa-esp32s3-elf-g++ 13.2.0` (`-fno-exceptions`, `-fno-rtti`, `-Wall -Wextra -Werror`) | **Host Tests:** `g++ 13.3.0` (`-Wall -Wextra -Werror -fsanitize=address,undefined`)
**Firmware Build:** `source /home/sumeet/.espressif/tools/activate_idf_v5.3.3.sh && cd /home/sumeet/Desktop/esp_idf/neopixel_project_ogmen && idf.py build && idf.py size`
**Host Tests (`ASan` + `UBSan`):** `cmake -S tests -B tests/build-asan -DCMAKE_BUILD_TYPE=Debug -DENABLE_SANITIZERS=ON && cmake --build tests/build-asan --parallel && ctest --test-dir tests/build-asan --output-on-failure`
**Measured Static Footprint (`idf.py size`):** `245600` bytes total image (`0x3bfd0` `.bin`, `77%` partition free); `DIRAM` `62003 / 341760` bytes (`18.14%`); `Flash Code` `118954` B; `Flash Data` `50580` B.
**Legend:** `[x]` ✅ **PASS** (verified in code/build/test output) | `[ ]` ❌ **FAIL** (remaining gap)

---

## 1. Project Baseline

- [x] ✅ **PASS** — Project declares C++17 dialect (`cxx_std_17` in all 4 `CMakeLists.txt` files and `tests/CMakeLists.txt`).
- [x] ✅ **PASS** — All C++ targets enforce `CXX_STANDARD_REQUIRED ON` and `CXX_EXTENSIONS OFF`.
- [x] ✅ **PASS (N/A)** — No custom C targets authored (`extern "C" void app_main(void)` bridges cleanly to ESP-IDF's C startup).
- [x] ✅ **PASS** — Compiler, stdlib, platform, `-fno-exceptions`, `-fno-rtti`, `-Wall -Wextra -Werror`, and sanitizer profiles are documented above.
- [x] ✅ **PASS** — Native ESP-IDF and host CMake builds both succeed cleanly (`neopixel_project_ogmen.bin`, `0x3bfd0 bytes`; `ctest` `1/1` passed).
- [x] ✅ **PASS** — Build, test, format, static-analysis (`clang-format --dry-run --Werror`, `clang-tidy`), and sanitizer commands are documented and verified.
- [x] ✅ **PASS** — Production (`components/`, `main/`) and tests (`tests/`) are cleanly separated.

---

## 2. Every Change

- [x] ✅ **PASS** — Clear layer boundaries (`neopixel_hal` → `neopixel_driver` → `neopixel_animations` → `main`).
- [x] ✅ **PASS** — Smallest coherent implementation chosen across all 4 layers.
- [x] ✅ **PASS** — Domain naming enforced (`PascalCase` / `snake_case` / trailing `_`) and magic numbers replaced with named `constexpr` constants (`kBytesPerPixel`, `kMaxChannelValue`, `kBreathePeriodFrames`, `kAlternateHoldFrames`, `kColorPink`).
- [x] ✅ **PASS** — Formatting rules stored in `.clang-format` (4 spaces, no tabs, `<= 100` cols) and header hygiene clean (`neopixel_hal.hpp` forward-declares `rmt_channel_t`/`rmt_encoder_t`).
- [x] ✅ **PASS** — Strict target warnings (`-Wall -Wextra -Werror`) enabled and warning-free across all 4 ESP-IDF targets and host `tests/`.
- [x] ✅ **PASS** — Host unit tests (`tests/test_neopixel.cpp`) verify normal behavior, boundary values (`0`, `1`, `SIZE_MAX` overflow), out-of-range indexes, uninitialized calls, HAL hardware error propagation, all 4 animations, and multi-thread instance isolation.
- [x] ✅ **PASS (N/A baseline)** — Baseline unit test suite established (`ctest` 1/1 passing under ASan/UBSan).
- [x] ✅ **PASS** — Public headers (`neopixel_hal.hpp`, `neopixel_driver.hpp`, `animations.hpp`) document preconditions, postconditions, `hal_` lifetime, ownership, thread-safety, units, and errors.
- [x] ✅ **PASS** — No secrets, credentials, or build artifacts tracked (`.gitignore` excludes `**/build/`, `sdkconfig`, `sdkconfig.old`).

---

## 3. C++17 Correctness

- [x] ✅ **PASS** — Strict C++17 only (zero C++20/23 features).
- [x] ✅ **PASS** — RAII manages all resources (`~NeopixelHal()` calls `deinit()`, `std::vector` manages buffers; zero raw `new`/`delete`).
- [x] ✅ **PASS** — Ownership is explicit (`NeopixelHal` deletes copy/assign; `NeopixelDriver` borrows `IPixelTransmitter&`).
- [x] ✅ **PASS** — Borrowed `hal_` lifetime (`hal` must outlive `NeopixelDriver`) is documented in `neopixel_driver.hpp` and upheld in `main.cpp` and `tests/`.
- [x] ✅ **PASS** — Uses `const`, `enum class Status`, `uint8_t`, `size_t`, and `std::chrono` (`kFrameDelay`, `kTransmitTimeout`, `kResetLatch`).
- [x] ✅ **PASS** — Error handling checks both `strip.init()` and `strip.show()` in `main/src/main.cpp` (errors logged, never silently discarded).
- [x] ✅ **PASS** — Exceptions disabled (`sdkconfig`) and cannot cross `extern "C" void app_main(void)`.
- [x] ✅ **PASS** — No hidden globals or hidden construction (`hal`, `strip`, `anim_index`, `step` are explicit).
- [x] ✅ **PASS** — Real hardware boundary uses abstract interface `hal::IPixelTransmitter` (implemented by `NeopixelHal` on ESP32-S3 and `FakeTransmitter` in host tests).
- [x] ✅ **PASS** — Non-thread-safe concurrency invariant is documented on `IPixelTransmitter`, `NeopixelHal`, and `NeopixelDriver`.
- [x] ✅ **PASS** — Static `idf.py size` footprint recorded and live ESP32-S3 serial telemetry verified on `/dev/ttyACM0` (`I (4790) app_main: Switching to Chase (last frame: 1986 us, stack free: 1672 words)`, `I (9290) app_main: Switching to Alternate (last frame: 1986 us, stack free: 1672 words)`).

---

## 4. Boundary, Header & Numeric Safety

- [x] ✅ **PASS** — Required standard headers (`<cstdint>`, `<cstddef>`, `<limits>`, `<chrono>`, `<vector>`, `<array>`) explicitly included.
- [x] ✅ **PASS** — Headers guarded (`#pragma once`) and symbols scoped (`hal`, `driver`, `app`).
- [x] ✅ **PASS** — Bounds, pointers, and GPIO range checked (`set_pixel`, `transmit`, `init`).
- [x] ✅ **PASS** — `NeopixelDriver::init()` checks `led_count_ > std::numeric_limits<size_t>::max() / kBytesPerPixel` before `led_count_ * kBytesPerPixel` (verified by unit test).
- [x] ✅ **PASS** — Single owner and single cleanup path (`NeopixelHal::deinit()` resets `enabled_`, `encoder_`, `channel_`).
- [x] ✅ **PASS** — Zero dynamic allocations inside the `30 ms` animation loop (`pixels_` and `grb_buffer_` allocated once in `init()`).
- [x] ✅ **PASS** — `components/neopixel_hal/CMakeLists.txt` uses `PRIV_REQUIRES esp_driver_rmt` so RMT headers never leak to upper layers.

---

## 5. Legacy & Package Compatibility

- [x] ✅ **PASS (N/A)** — Internal firmware project with no external legacy ABI consumers (`app_main` is the only `extern "C"` boundary).
- [x] ✅ **PASS** — `neopixel_hal.hpp` hides vendor RMT headers behind `struct rmt_channel_t;` / `struct rmt_encoder_t;` forward declarations and exposes `IPixelTransmitter`.

---

## 6. Quality Gates

- [x] ✅ **PASS** — Clean ESP-IDF build succeeds (`neopixel_project_ogmen.bin`, `0x3bfd0 bytes`, `esp32s3`, `v5.3.3`, `-Wall -Wextra -Werror`).
- [x] ✅ **PASS** — Host unit tests (`ctest`) pass (`1/1` passed in `0.01s`).
- [x] ✅ **PASS** — `clang-format --dry-run --Werror` passes (`0` violations across all headers/sources/tests), and `clang-tidy -p tests/build-asan` passes with `0` warnings on `neopixel_driver.cpp`, `animations.cpp`, and `test_neopixel.cpp` (`neopixel_hal.cpp` / `main.cpp` target Xtensa GCC flags).
- [x] ✅ **PASS** — `AddressSanitizer` and `UndefinedBehaviorSanitizer` pass (`neopixel_tests` built and executed with `-fsanitize=address,undefined`).
- [x] ✅ **PASS** — `ThreadSanitizer` host test passes under disabled ASLR (`setarch x86_64 -R ./tests/build-tsan/neopixel_tests` -> `All neopixel host unit tests passed.`).
- [x] ✅ **PASS** — Flashed to ESP32-S3 (`/dev/ttyACM0`) and observed live boot + frame/stack telemetry (`last frame: 1986 us, stack free: 1672 words`).
- [x] ✅ **PASS** — Integration boundary tests cover `NeopixelDriver` + `neopixel_animations` against `FakeTransmitter` (`IPixelTransmitter`).
- [x] ✅ **PASS** — GitHub Actions CI workflow added in `.github/workflows/ci.yml` (runs host ASan/UBSan, TSan, and ESP-IDF `v5.3.3` firmware build).

---

## 7. Review & Release

- [ ] ❌ **FAIL** — Local Git repo initialized and files staged (`git add .`), **but** initial commit requires setting `git user.name`/`user.email`, peer review approval, and release tag.
