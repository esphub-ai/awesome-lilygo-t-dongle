// SPDX-License-Identifier: MIT
#include "eh_agent.h"

extern "C" void lilygo_display_main(void);

extern "C" void app_main(void)
{
    // The upstream demo has no Wi-Fi code, so EspHub manages the station connection.
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    lilygo_display_main();
}
