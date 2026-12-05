// SPDX-License-Identifier: MIT
#include "eh_agent.h"

// LILYGO's factory sketch, built from t_dongle_factory.
void setup();
void loop();

extern "C" void app_main(void)
{
    // The sketch only joined a hard-coded network, so EspHub manages the station instead.
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    setup();
    for (;;) {
        loop();
    }
}
