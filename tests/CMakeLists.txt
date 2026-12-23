cmake_minimum_required(VERSION 3.20)
project(neopixel_host_tests LANGUAGES CXX)

option(ENABLE_SANITIZERS "Enable ASan and UBSan on host tests" ON)
option(ENABLE_TSAN "Enable ThreadSanitizer on host tests (disable ENABLE_SANITIZERS)" OFF)

find_package(Threads REQUIRED)

add_executable(neopixel_tests
    test_neopixel.cpp
    ../components/neopixel_driver/src/neopixel_driver.cpp
    ../components/neopixel_animations/src/animations.cpp
)

target_include_directories(neopixel_tests PRIVATE
    ../components/neopixel_hal/include
    ../components/neopixel_driver/include
    ../components/neopixel_animations/include
)

target_link_libraries(neopixel_tests PRIVATE Threads::Threads)
target_compile_features(neopixel_tests PRIVATE cxx_std_17)
set_target_properties(neopixel_tests PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
target_compile_options(neopixel_tests PRIVATE -Wall -Wextra -Werror)

if(ENABLE_TSAN)
    target_compile_options(neopixel_tests PRIVATE -fsanitize=thread -fno-omit-frame-pointer -g)
    target_link_options(neopixel_tests PRIVATE -fsanitize=thread)
elseif(ENABLE_SANITIZERS)
    target_compile_options(neopixel_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -g)
    target_link_options(neopixel_tests PRIVATE -fsanitize=address,undefined)
endif()

enable_testing()
add_test(NAME neopixel_unit_tests COMMAND neopixel_tests)
