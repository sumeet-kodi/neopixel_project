# Ogmen Robotics C/C++17 Standards Checklist — `neopixel_project`

**Target:** `esp32s3` (ESP-IDF `v5.3.3`) | **Components:** `neopixel_hal`, `neopixel_driver`, `neopixel_animations`, `main`
**Legend:** `[x]` ✅ **PASS** (verified in code/build output) | `[ ]` ❌ **FAIL** (missing or violates standard)

---

## 1. Project Baseline

- [x] ✅ **PASS** — Project declares C++17 dialect (`cxx_std_17` in all 4 `CMakeLists.txt` files; `cppStandard: c++17` in `.vscode/settings.json`).
- [x] ✅ **PASS** — All C++ targets enforce `CXX_STANDARD_REQUIRED ON` and `CXX_EXTENSIONS OFF`.
- [x] ✅ **PASS (N/A)** — No custom C targets authored (`extern "C" void app_main(void)` bridges cleanly to ESP-IDF's C startup).
- [ ] ❌ **FAIL** — Compiler, stdlib, platform, `-fno-exceptions`, `-fno-rtti`, warning flags, and sanitizer profiles are not documented in a build profile spec.
- [x] ✅ **PASS** — Native build is reproducible cleanly (`idf.py fullclean && idf.py set-target esp32s3 && idf.py build` passes on `v5.3.3`).
- [ ] ❌ **FAIL** — Build, test, format, static-analysis, and sanitizer commands are not yet set up (`ctest`, `clang-format`, `clang-tidy`, `ASan`/`UBSan` missing).
- [ ] ❌ **FAIL** — Production code (`components/`, `main/`) is separated, **but** no `tests/` directory exists yet.

---

## 2. Every Change

- [x] ✅ **PASS** — Clear layer boundaries (`neopixel_hal` → `neopixel_driver` → `neopixel_animations` → `main`).
- [x] ✅ **PASS** — Smallest coherent implementation chosen across all 4 layers.
- [ ] ❌ **FAIL** — Magic numbers remain: `255` and `3` in `neopixel_driver.hpp` / `neopixel_driver.cpp`; `100`, `50`, `5`, `99`, `8` in `animations.cpp`.
- [ ] ❌ **FAIL** — Formatting is clean (4 spaces, no tabs, `<= 100` cols), **but** `neopixel_hal.hpp` exposes RMT hardware headers instead of forward-declaring them.
- [ ] ❌ **FAIL** — Strict target warnings (`-Wall -Wextra -Werror`) are not explicitly enforced on project components.
- [ ] ❌ **FAIL** — Automated unit tests for normal, boundary (`0`, `SIZE_MAX`), invalid input, and failure paths do not exist (only manual hardware testing done).
- [ ] ❌ **FAIL** — No automated regression test suite exists.
- [ ] ❌ **FAIL** — Public headers lack formal API contracts (preconditions, postconditions, `hal_` lifetime, thread-safety, error table).
- [x] ✅ **PASS** — No secrets, credentials, or build artifacts tracked (`.gitignore` excludes `build/`, `sdkconfig`, `sdkconfig.old`).

---

## 3. C++17 Correctness

- [x] ✅ **PASS** — Strict C++17 only (zero C++20/23 features such as `std::span`, `std::expected`, `ranges`, or `concepts`).
- [x] ✅ **PASS** — RAII manages all resources (`~NeopixelHal()` calls `deinit()`, `std::vector` manages buffers; zero raw `new`/`delete`).
- [x] ✅ **PASS** — Ownership is explicit (`NeopixelHal` deletes copy/assign; `NeopixelDriver` borrows `hal_` by reference).
- [ ] ❌ **FAIL** — Borrowed `hal_` lifetime rule (`hal` must outlive `NeopixelDriver`) is upheld by scope in `main.cpp`, **but** not documented in `neopixel_driver.hpp`.
- [ ] ❌ **FAIL** — Uses `const`, `enum class Status`, `uint8_t`, `size_t`, **but** delays (`kFrameDelayMs`, `kTransmitTimeoutMs`) use raw integers instead of `std::chrono::milliseconds`.
- [ ] ❌ **FAIL** — `main/src/main.cpp` line 33 calls `strip.show();` and **discards** its `hal::Status` return value.
- [x] ✅ **PASS** — Exceptions disabled (`sdkconfig`) and cannot cross `extern "C" void app_main(void)`.
- [x] ✅ **PASS** — No hidden globals or hidden construction (`hal`, `strip`, `anim_index`, `step` are explicit).
- [ ] ❌ **FAIL** — `NeopixelDriver` depends on concrete `hal::NeopixelHal&` instead of an abstract `hal::IPixelTransmitter&` interface, blocking fake/mock unit tests.
- [ ] ❌ **FAIL** — Concurrency / thread-safety invariants are not documented on `NeopixelHal` or `NeopixelDriver`.
- [ ] ❌ **FAIL** — Real-time timing, stack high-water mark, and heap budgets are not measured or regression-guarded.

---

## 4. Boundary, Header & Numeric Safety

- [x] ✅ **PASS** — Required standard headers (`<cstdint>`, `<cstddef>`, `<vector>`, `<array>`) are explicitly included.
- [x] ✅ **PASS** — Headers are guarded (`#pragma once`) and symbols are scoped in namespaces (`hal`, `driver`, `app`).
- [x] ✅ **PASS** — Bounds and pointers checked (`set_pixel` checks `index < pixels_.size()`; `transmit` checks `nullptr` / `count == 0`; `init` checks `gpio_pin_`).
- [ ] ❌ **FAIL** — `neopixel_driver.cpp` line 20 computes `led_count_ * 3` without checking `led_count_ <= SIZE_MAX / 3` for integer overflow first.
- [x] ✅ **PASS** — Single owner and single cleanup path (`NeopixelHal::deinit()` resets `enabled_`, `encoder_`, `channel_`).
- [x] ✅ **PASS** — Zero dynamic allocations inside the `30 ms` animation loop (`pixels_` and `grb_buffer_` allocated once in `init()`).
- [ ] ❌ **FAIL** — `components/neopixel_hal/CMakeLists.txt` uses `REQUIRES esp_driver_rmt` instead of `PRIV_REQUIRES esp_driver_rmt`, leaking RMT headers to upper layers.

---

## 5. Legacy & Package Compatibility

- [x] ✅ **PASS (N/A)** — Internal firmware project with no external legacy ABI consumers (`app_main` is the only `extern "C"` boundary).
- [ ] ❌ **FAIL** — If `neopixel_hal` is reused as an external package, `neopixel_hal.hpp` currently leaks vendor RMT headers (`driver/rmt_tx.h`, etc.) instead of hiding them behind forward declarations / interface.

---

## 6. Quality Gates

- [x] ✅ **PASS** — Clean ESP-IDF build succeeds (`neopixel_project.bin`, `0x3be90 bytes`, `esp32s3`, `v5.3.3`).
- [ ] ❌ **FAIL** — Host unit tests (`ctest`) have not been written or run.
- [ ] ❌ **FAIL** — Static analysis (`clang-tidy`) and formatting checks (`clang-format --dry-run`) have not been run.
- [ ] ❌ **FAIL** — `AddressSanitizer` and `UndefinedBehaviorSanitizer` have not been run (no host test build).
- [ ] ❌ **FAIL** — `ThreadSanitizer` / concurrency verification has not been run.
- [ ] ❌ **FAIL** — Embedded stack, timing, and fragmentation measurements are not recorded.
- [ ] ❌ **FAIL** — Automated integration tests covering layer boundaries do not exist.
- [ ] ❌ **FAIL** — No CI pipeline configured to run build/test/sanitizer gates.

---

## 7. Review & Release

- [ ] ❌ **FAIL** — Not initialized as a Git repository yet (no focused commits, PR description, peer review approval, or release notes).
