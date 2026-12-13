#include <cstdio>

#include "app.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * Entry point of the ESP-NOW node firmware.
 *
 * The whole node runs in the app task; here we only choose the core and start
 * it. Change kNodeCore to move everything (app loop, LED, ESP-NOW tasks) to
 * core 0 or core 1.
 */

namespace
{
    constexpr int kNodeCore = 0; // 0 or 1
}

extern "C" void app_main(void)
{
    const AppResult res = app::start(kNodeCore);
    if (res != AppResult::Ok)
    {
        std::printf("[NODE] start failed: %s\n", appResultText(res));
        for (;;)
        {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    // The node runs in its own task; the main task can just idle.
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
