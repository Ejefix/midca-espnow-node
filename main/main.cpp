#include <cstdio>

#include "espnow_node_api.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * Entry point: the node is one object. The only knob is the core it runs on.
 */
namespace
{
    constexpr int kNodeCore = 0;
    constexpr uint32_t kPollMs = 10;
} // namespace

extern "C" void app_main(void)
{
    espnowNodeAPI::EspNowNode node;

    const AppResult res = node.init(kNodeCore);
    if (res != AppResult::Ok)
    {
        std::printf("[NODE] init failed: %s\n", appResultText(res));

        for (;;)
        {
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    for (;;)
    {
        node.begin();
        vTaskDelay(pdMS_TO_TICKS(kPollMs));
    }
}
