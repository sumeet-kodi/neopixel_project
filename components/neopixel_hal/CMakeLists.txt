idf_component_register(
    SRCS "src/neopixel_hal.cpp"  #to include cpp file
    INCLUDE_DIRS "include"       #to include header file
    REQUIRES esp_driver_rmt     #rmt driver block required
)

target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
set_target_properties(${COMPONENT_LIB} PROPERTIES
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
) #these force c++17
