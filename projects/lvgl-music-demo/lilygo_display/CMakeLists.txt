# Build the official LilyGo-Display-IDF example (LVGL 8.3 music demo with the board's display, touch and
# PMU drivers) from immutable upstream source. Upstream selects the board through main/Kconfig.projbuild,
# which is only present after the fetch, so the board symbol is defined on this component instead.
set(lilygo_board CONFIG_LILYGO_T_DONGLE_S3)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    find_package(Git REQUIRED)
    set(codeload https://codeload.github.com)

    FetchContent_Declare(lilygo_display_upstream
        URL ${codeload}/Xinyuan-LilyGO/LilyGo-Display-IDF/tar.gz/b1a1cc54994bf1b417e3bb30c437bbe1036bff7f
        URL_HASH SHA256=268cdfc1c84d04f5a1e589ec0d0e29b2fbddf1a473e2ced575ef27f9bd70b262
        PATCH_COMMAND "${GIT_EXECUTABLE}" apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/../esphub.patch")
    # Submodules at the gitlinks recorded by the upstream commit.
    FetchContent_Declare(lilygo_display_sensorlib
        URL ${codeload}/lewisxhe/SensorLib/tar.gz/b50ac6f80098d432bc26fc2c635c43e2b7a2ffdb
        URL_HASH SHA256=9fc582d6602ac7cfffc78bea5e847a04058f9a54454f6be5c2cc5e9ba0b64523)
    FetchContent_Declare(lilygo_display_xpowerslib
        URL ${codeload}/lewisxhe/XPowersLib/tar.gz/5a751d808eb218cfc21de57b1ada19eee0da410a
        URL_HASH SHA256=e92f83f5d3e3eee66b7ae26450a57905632779e36ba64f7ffa56a8939ea11dcd)
    foreach(dep lilygo_display_upstream lilygo_display_sensorlib lilygo_display_xpowerslib)
        FetchContent_GetProperties(${dep})
        if(NOT ${dep}_POPULATED)
            FetchContent_Populate(${dep})
        endif()
    endforeach()

    set(app "${lilygo_display_upstream_SOURCE_DIR}/main")
    set(st7735 "${lilygo_display_upstream_SOURCE_DIR}/components/esp_lcd_st7735")
    set(sensorlib "${lilygo_display_sensorlib_SOURCE_DIR}/src")
    set(xpowers "${lilygo_display_xpowerslib_SOURCE_DIR}/src")

    # Same source sets as upstream main/CMakeLists.txt and the SensorLib, XPowersLib and
    # esp_lcd_st7735 components. Board-specific code is guarded by the board symbol.
    file(GLOB app_sources "${app}/*.c" "${app}/*.cpp")
    file(GLOB sensorlib_sources "${sensorlib}/*.cpp" "${sensorlib}/touch/*.cpp" "${sensorlib}/platform/*.cpp")
    file(GLOB xpowers_sources "${xpowers}/*.cpp")
    set(sources ${app_sources} "${st7735}/esp_lcd_st7735.c" ${sensorlib_sources} ${xpowers_sources})

    set(includes
        "${app}"
        "${st7735}/include"
        "${sensorlib}" "${sensorlib}/REG" "${sensorlib}/touch" "${sensorlib}/platform"
        "${xpowers}" "${xpowers}/REG")
endif()

idf_component_register(
    SRCS ${sources}
    PRIV_INCLUDE_DIRS ${includes}
    PRIV_REQUIRES driver esp_driver_gpio esp_driver_i2c esp_driver_spi esp_lcd esp_timer
        lvgl__lvgl)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        ${lilygo_board}=1
        # Upstream's SensorLib and XPowersLib Kconfig defaults: the ESP-IDF >= 5.0 I2C master API.
        CONFIG_SENSORLIB_ESP_IDF_NEW_API=1
        CONFIG_XPOWERS_ESP_IDF_NEW_API=1)
    target_compile_options(${COMPONENT_LIB} PRIVATE
        -Wno-error=format
        -Wno-error=deprecated-declarations
        -Wno-error=unused-variable
        -Wno-error=unused-but-set-variable
        -Wno-error=unused-function
        -Wno-error=missing-field-initializers
        -Wno-error=maybe-uninitialized
        -Wno-error=sign-compare
        -Wno-error=switch)
endif()
