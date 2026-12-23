idf_component_register(
    SRCS "src/neopixel_driver.cpp"   # Driver cpp req
    INCLUDE_DIRS "include"           # Driver layer header req
    REQUIRES neopixel_hal            # depedency on hal layer
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
set_target_properties(${COMPONENT_LIB} PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
