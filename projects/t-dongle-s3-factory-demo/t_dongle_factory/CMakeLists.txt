# Build LILYGO's T-Dongle-S3 factory sketch (examples/factory_screen) as ESP-IDF code. The sketch,
# its ST7735 driver, boot image and fonts are downloaded from the pinned upstream commit and checked
# against SHA-256 digests; esphub.patch is the only change to upstream source. compat/ implements the
# Arduino-ESP32 calls the sketch makes (GPIO, LEDC, SD_MMC, WiFi.RSSI, FastLED APA102) on ESP-IDF.
set(upstream_commit fda1b85f75851e6dea66a5eb35f8d8e1bafcebea)
set(upstream_files
    factory_screen.ino 58f64b312220a2ea429fd1530f58b5b741745be097bb9a5d1f4afe92a1daeed4
    esp_lcd_st7735.c 9547c2c5309e1c6d303ec8c3980fb404ee22369446bd0ca0c827a1b644db7e4f
    esp_lcd_st7735.h 83f8eba5983006b308693cdcd69034168534f1e68b701ec7337293119ab1897f
    img_t_dongle_s3_ce_fcc.c c97e69bfea8294e08c8cf7ca002d4c06d16272a538be3b0d22643c5c5335312e
    lv_font_maplemomo_12.c 64915b1b5bb76a5af5d0f9c2be5d2324537ee2a8e0bdfd407b0821bc61ae08e3
    lv_font_maplemomo_14.c 95e3a83eedf07df4f8ed9fe56ca9316b4f351a32db88b12ca88984df03d7fab1
    lv_font_maplemomo_16.c a2874aed429340f0bb2dc33341e2ed5475a8ae2fd511635bcb2785b340779444)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    set(patch "${CMAKE_CURRENT_LIST_DIR}/../esphub.patch")
    file(SHA256 "${patch}" patch_sha256)
    set(root "${CMAKE_BINARY_DIR}/t_dongle_s3_upstream")
    set(example "${root}/examples/factory_screen")
    set(stamp "${root}/.patched-${patch_sha256}")
    if(NOT EXISTS "${stamp}")
        file(REMOVE_RECURSE "${root}")
        set(raw https://raw.githubusercontent.com/Xinyuan-LilyGO/T-Dongle-S3/${upstream_commit})
        while(upstream_files)
            list(POP_FRONT upstream_files name sha256)
            file(DOWNLOAD "${raw}/examples/factory_screen/${name}" "${example}/${name}"
                EXPECTED_HASH SHA256=${sha256} TLS_VERIFY ON)
        endwhile()
        find_package(Git REQUIRED)
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" apply --no-index --whitespace=nowarn "${patch}"
            WORKING_DIRECTORY "${root}"
            COMMAND_ERROR_IS_FATAL ANY)
        file(TOUCH "${stamp}")
    endif()
    # Arduino compiles a sketch as C++.
    configure_file("${example}/factory_screen.ino" "${CMAKE_CURRENT_BINARY_DIR}/factory_screen.cpp" COPYONLY)

    set(sources
        "${CMAKE_CURRENT_BINARY_DIR}/factory_screen.cpp"
        "${example}/esp_lcd_st7735.c"
        "${example}/img_t_dongle_s3_ce_fcc.c"
        "${example}/lv_font_maplemomo_12.c"
        "${example}/lv_font_maplemomo_14.c"
        "${example}/lv_font_maplemomo_16.c"
        compat/arduino_compat.cpp)
    set(includes "${example}" compat)
endif()

idf_component_register(
    SRCS ${sources}
    PRIV_INCLUDE_DIRS ${includes}
    PRIV_REQUIRES esp_driver_gpio esp_driver_ledc esp_driver_sdmmc esp_driver_spi esp_lcd esp_timer
        esp_wifi fatfs sdmmc lvgl__lvgl)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_options(${COMPONENT_LIB} PRIVATE
        -Wno-error=format
        -Wno-error=deprecated-declarations
        -Wno-error=missing-field-initializers
        -Wno-error=maybe-uninitialized
        -Wno-error=unused-variable
        -Wno-error=unused-but-set-variable
        -Wno-error=unused-function)
endif()
