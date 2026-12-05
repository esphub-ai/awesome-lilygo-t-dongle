// SPDX-License-Identifier: MIT
#include "eh_agent.h"
#include "factory.h"

void app_main(void)
{
    // The upstream example joined a hard-coded network; EspHub manages the station instead.
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    tdongle_factory_main();
}
