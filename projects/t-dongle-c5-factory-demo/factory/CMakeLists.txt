# Native ESP-IDF rewrite of the LILYGO T-Dongle-C5 Factory example (see ../NOTICE.md).
# factory_logic.c and factory_ui.c hold the example's behaviour and screen and have no
# ESP-IDF dependencies; factory_board.c binds them to the T-Dongle-C5 hardware.
idf_component_register(
    SRCS "factory_board.c" "factory_logic.c" "factory_ui.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES esp_driver_gpio esp_driver_spi esp_driver_sdspi esp_lcd esp_timer esp_wifi
        fatfs sdmmc lvgl__lvgl)
