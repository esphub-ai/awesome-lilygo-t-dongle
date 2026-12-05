// SPDX-License-Identifier: MIT
#include "eh_agent.h"
#include "esp_log.h"
#include "led_web.h"
#include "sdkconfig.h"

static const char *TAG = "main";

void app_main(void)
{
    led_web_hardware_init();
    ESP_ERROR_CHECK(eh_agent_start());

    // Serve the web page at https://<device-slug>.esphub.sh as well as on the LAN.
    // The T-Dongle-C5 keeps the tunnel buffers in PSRAM; the T-Dongle-S3 has none and
    // reserves about 47 KiB of internal RAM here instead.
#if CONFIG_SPIRAM
    eh_tunnel_config_t tunnel = EH_TUNNEL_CONFIG_DEFAULT();
#else
    eh_tunnel_config_t tunnel = EH_TUNNEL_CONFIG_NO_PSRAM();
#endif
    esp_err_t err = eh_tunnel_enable(&tunnel);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esphub.sh tunnel disabled, LAN only: %s", esp_err_to_name(err));
    }

    ESP_ERROR_CHECK(led_web_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
}
