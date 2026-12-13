#include <cstdio>

#include "espnow_node.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * Entry point: the node is one object. The only knob is the core it runs on.
 */
namespace
{
    constexpr int kNodeCore = 0;
} // namespace

extern "C" void app_main(void)
{
    EspNowNode node{kNodeCore};

    const AppResult res = node.start();
    if (res != AppResult::Ok)
    {
        std::printf("[NODE] start failed: %s\n", appResultText(res));
    }

    /* The node lives in its own task; the main task only idles. */
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
