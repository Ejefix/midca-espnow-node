#include <cstdio>

#include "espnow_node_api.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * Entry point: the node is one object behind the espnowNodeAPI facade.
 * The only knob is the core it runs on.
 */
namespace
{
    constexpr int kNodeCore = 0;
    constexpr uint32_t kPollMs = 10;
} // namespace

extern "C" void app_main(void)
{
    const AppResult res = espnowNodeAPI::init(kNodeCore);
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
        espnowNodeAPI::begin();
        vTaskDelay(pdMS_TO_TICKS(kPollMs));
    }
}
