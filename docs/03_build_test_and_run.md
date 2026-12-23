# How to Build, Test & Run

- **Status:** Active quick-start & operator guide
- **Primary objective:** Exact copy-paste commands to run host unit tests, sanitizers, formatting checks, and ESP32-S3 hardware flashing/monitoring.
- **Prerequisites:** Linux PC with `cmake`, `g++`, `clang-format`, `clang-tidy`; ESP-IDF `v5.3.3` (`eim`); ESP32-S3 wired to a 64-LED WS2812B strip on **GPIO 48** (external 5 V power + shared GND with ESP32-S3).

---

## 1. Environment Quick Reference

All commands below assume you start in the repo root (e.g. `/home/sumeet/Desktop/esp_idf/neopixel_github`):

| Task | Where It Runs | Needs ESP32-S3? |
| :--- | :--- | :--- |
| Host Unit Tests (`ASan` + `UBSan`) | `[YOUR PC]` | No |
| Thread Safety Check (`TSan`) | `[YOUR PC]` | No |
| Formatting & Static Analysis | `[YOUR PC]` | No |
| Build, Flash & Serial Telemetry | `[YOUR PC + ESP32-S3]` | Yes (`/dev/ttyACM0`) |

---

## 2. Run Host Unit Tests (No Hardware Needed)

### A. Memory & Bug Check (`ASan` + `UBSan`)

`[YOUR PC]` Configure, build, and run with `ctest`:

```bash
cd /home/sumeet/Desktop/esp_idf/neopixel_github
cmake -S tests -B tests/build-asan -DCMAKE_BUILD_TYPE=Debug -DENABLE_SANITIZERS=ON
cmake --build tests/build-asan --parallel
ctest --test-dir tests/build-asan --output-on-failure -V
```

**Expected output:**

```text
All neopixel host unit tests passed.
1/1 Test #1: neopixel_unit_tests ..............   Passed    0.01 sec

100% tests passed, 0 tests failed out of 1
```

*(After code changes, re-run only the last two commands: `cmake --build tests/build-asan --parallel && ctest --test-dir tests/build-asan --output-on-failure -V`.)*

### B. Thread / Data-Race Check (`TSan`)

`[YOUR PC]` Configure and build with `-fsanitize=thread`, then execute with ASLR disabled for that command:

```bash
cd /home/sumeet/Desktop/esp_idf/neopixel_github
cmake -S tests -B tests/build-tsan -DCMAKE_BUILD_TYPE=Debug -DENABLE_SANITIZERS=OFF -DENABLE_TSAN=ON
cmake --build tests/build-tsan --parallel
setarch x86_64 -R ./tests/build-tsan/neopixel_tests
```

**Expected output:**

```text
All neopixel host unit tests passed.
```

> [!NOTE]
> `setarch x86_64 -R` disables ASLR for that single process so GCC `ThreadSanitizer` does not abort with `FATAL: ThreadSanitizer: unexpected memory mapping` on newer Linux kernels.

---

## 3. Code Formatting & Static Analysis

### Check Formatting (`clang-format`)

`[YOUR PC]` Dry-run check (fails if any file violates `.clang-format`):

```bash
cd /home/sumeet/Desktop/esp_idf/neopixel_github
clang-format --dry-run --Werror \
  components/*/include/*.hpp components/*/src/*.cpp \
  main/include/*.hpp main/src/*.cpp tests/*.cpp
```

`[YOUR PC]` Auto-fix formatting in place (omit `--dry-run --Werror` and pass `-i`):

```bash
clang-format -i \
  components/*/include/*.hpp components/*/src/*.cpp \
  main/include/*.hpp main/src/*.cpp tests/*.cpp
```

### Static Analysis (`clang-tidy`)

`[YOUR PC]` Uses the compile database generated inside `tests/build-asan`:

```bash
clang-tidy -p tests/build-asan \
  components/neopixel_driver/src/neopixel_driver.cpp \
  components/neopixel_animations/src/animations.cpp \
  tests/test_neopixel.cpp
```

*(Note: `neopixel_hal.cpp` and `main.cpp` are compiled by the ESP-IDF Xtensa toolchain, so they are verified via `-Wall -Wextra -Werror` during `idf.py build`.)*

---

## 4. Build, Flash & Monitor on ESP32-S3

### Step 1: Activate ESP-IDF `v5.3.3`

`[YOUR PC]` In each new terminal session:

```bash
source /home/sumeet/.espressif/tools/activate_idf_v5.3.3.sh
cd /home/sumeet/Desktop/esp_idf/neopixel_github
```

### Step 2: Check Serial Port & Build Firmware

`[YOUR PC + ESP32-S3]` Plug in the ESP32-S3 via USB and check the device name (usually `/dev/ttyACM0`):

```bash
ls -l /dev/ttyACM* /dev/ttyUSB*
idf.py set-target esp32s3
idf.py build && idf.py size
```

*(Only run `idf.py set-target esp32s3` the first time or after deleting `build/`/`sdkconfig`; after that `idf.py build` is enough.)*

**Verified footprint output:**
- `.bin` size: `0x3bfd0` bytes (`245600` bytes total image, `77%` partition free)
- `DIRAM`: `62003 / 341760` bytes (`18.14%`)

### Step 3: Flash & Watch Live Serial Telemetry

`[YOUR PC + ESP32-S3]`

```bash
idf.py -p /dev/ttyACM0 flash monitor
```

Press **`Ctrl+]`** to exit `idf.py monitor`.

**Verified live serial output:**

```text
I (300) gpio: GPIO[48]| InputEn: 0| OutputEn: 1| OpenDrain: 0| Pullup: 1| Pulldown: 0| Intr:0
I (310) hal_neopixel: NeoPixel HAL ready on GPIO 48
I (310) app_main: Starting animation: Breathe
I (4790) app_main: Switching to Chase (last frame: 1986 us, stack free: 1672 words)
I (9290) app_main: Switching to Alternate (last frame: 1986 us, stack free: 1672 words)
```

---

## 5. Automated CI (`.github/workflows/ci.yml`)

Every push or pull request to GitHub automatically runs two jobs:
1. **`host-tests`** on `ubuntu-24.04` — runs `ASan`/`UBSan` tests and `TSan` tests.
2. **`esp32s3-firmware`** inside `espressif/idf:v5.3.3` — runs `idf.py set-target esp32s3 && idf.py build`.

---

## 6. Common Errors & Fixes

| Symptom | Cause | Fix |
| :--- | :--- | :--- |
| `idf.py: command not found` | ESP-IDF environment not loaded in this terminal | Run `source /home/sumeet/.espressif/tools/activate_idf_v5.3.3.sh` |
| `Permission denied: '/dev/ttyACM0'` | Linux user lacks serial port group permission | Run `sudo usermod -aG dialout $USER` and log out/in |
| `FATAL: ThreadSanitizer: unexpected memory mapping` | Host kernel ASLR conflicts with GCC `TSan` | Run with `setarch x86_64 -R ./tests/build-tsan/neopixel_tests` |
| `clang-tidy` fails missing `compile_commands.json` | `tests/build-asan` not configured yet | Run `cmake -S tests -B tests/build-asan -DCMAKE_BUILD_TYPE=Debug` first |
| LEDs don't light up after flash | Power/ground or wrong pin | Confirm WS2812B **DIN** is on **GPIO 48**, external 5 V is on, and strip GND is connected to ESP32-S3 GND |
