# Build LILYGO's T-Dongle-S2 factory sketch (example/factory) and the TFT_eSPI 2.4.43 library
# bundled with it as ESP-IDF code. Every upstream file is downloaded from the pinned commit and
# checked against upstream.sha256; esphub.patch is the only change to upstream source. compat/
# implements the Arduino-ESP32 2.x calls the sketch and TFT_eSPI make, on ESP-IDF drivers.
set(upstream_commit 86471ffc844bc619515af97d3a61d7e9daf7f327)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    set(patch "${CMAKE_CURRENT_LIST_DIR}/../esphub.patch")
    set(manifest "${CMAKE_CURRENT_LIST_DIR}/upstream.sha256")
    file(SHA256 "${patch}" patch_sha256)
    file(SHA256 "${manifest}" manifest_sha256)
    set(root "${CMAKE_BINARY_DIR}/t_dongle_s2_upstream")
    set(stamp "${root}/.patched-${manifest_sha256}-${patch_sha256}")
    if(NOT EXISTS "${stamp}")
        file(REMOVE_RECURSE "${root}")
        set(raw https://raw.githubusercontent.com/Xinyuan-LilyGO/T-Dongle-ESP32S2/${upstream_commit})
        file(STRINGS "${manifest}" entries)
        foreach(entry IN LISTS entries)
            if(NOT entry MATCHES "^([0-9a-f]+)  (.+)$")
                message(FATAL_ERROR "Bad upstream.sha256 line: ${entry}")
            endif()
            file(DOWNLOAD "${raw}/${CMAKE_MATCH_2}" "${root}/${CMAKE_MATCH_2}"
                EXPECTED_HASH SHA256=${CMAKE_MATCH_1} TLS_VERIFY ON)
        endforeach()
        find_package(Git REQUIRED)
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" apply --no-index --whitespace=nowarn "${patch}"
            WORKING_DIRECTORY "${root}"
            COMMAND_ERROR_IS_FATAL ANY)
        file(TOUCH "${stamp}")
    endif()
    # The Arduino builder compiles a sketch as C++ with Arduino.h included first.
    configure_file("${root}/example/factory/factory.ino" "${CMAKE_CURRENT_BINARY_DIR}/factory.cpp" COPYONLY)

    set(sources
        "${CMAKE_CURRENT_BINARY_DIR}/factory.cpp"
        "${root}/lib/TFT_eSPI/TFT_eSPI.cpp"
        compat/arduino_compat.cpp)
    set(includes compat "${root}/example/factory" "${root}/lib/TFT_eSPI")
endif()

idf_component_register(
    SRCS ${sources}
    PRIV_INCLUDE_DIRS ${includes}
    PRIV_REQUIRES eh_agent esp_driver_gpio esp_driver_i2c esp_driver_ledc esp_driver_sdspi esp_driver_spi
        esp_netif esp_timer esp_wifi fatfs lwip sdmmc spi_flash)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/factory.cpp" PROPERTIES
        COMPILE_OPTIONS "-include;Arduino.h")
    # Upstream code, built as published: silence its warnings instead of patching them.
    target_compile_options(${COMPONENT_LIB} PRIVATE
        -Wno-error=format-overflow
        -Wno-error=format
        -Wno-error=deprecated-declarations
        -Wno-error=maybe-uninitialized
        -Wno-error=unused-variable
        -Wno-error=unused-but-set-variable
        -Wno-error=unused-function
        -Wno-error=misleading-indentation
        -Wno-error=class-memaccess)
endif()
