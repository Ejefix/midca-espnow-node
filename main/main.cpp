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
    EspNowNode node;

    const AppResult res = node.init(kNodeCore);
    if (res != AppResult::Ok)
    {
        std::printf("[NODE] init failed: %s\n", appResultText(res));
    }

    /* Nothing else yet: init only. */
    for (;;)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
