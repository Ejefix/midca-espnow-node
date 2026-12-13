#include "app.h"

#include <cstdio>
#include "button.h"
#include "espnow.h"
#include "led.h"

/*
 * Integration layer: ESP-NOW is the main function; the button, the status LED
 * and the Ed25519 manufacturer check are auxiliary. Everything runs on the
 * core passed to app::start().
 */

namespace
{
    constexpr int kLedGpio = 48;
    constexpr uint32_t kLoopMs = 10;
    constexpr uint32_t kAppStack = 8192;
    constexpr UBaseType_t kAppPriority = 5;

    // The core the node task runs on; ESP-NOW inherits it via xPortGetCoreID().
    int gCore = 0;

    bool init()
    {
        if (led::init(kLedGpio, gCore) != LedInitResult::Ok)
        {
            std::printf("[APP] LED init failed\n");
            return false;
        }

        if (!button::init())
        {
            std::printf("[APP] button init failed\n");
            return false;
        }

        const EspNowInitResult net = espnow::init(gCore);
        if (net != EspNowInitResult::Ok)
        {
            std::printf("[APP] ESP-NOW init failed: %s\n", espNowInitResultText(net));
            return false;
        }

        return true;
    }

    void loop()
    {
        espnow::begin();
    }

    void appTask(void *)
    {
        if (!init())
        {
            // Not authorized or a peripheral failed: keep the alert LED on.
            for (;;)
            {
                vTaskDelay(pdMS_TO_TICKS(1000));
            }
        }

        for (;;)
        {
            loop();
            vTaskDelay(pdMS_TO_TICKS(kLoopMs));
        }

        vTaskDelete(nullptr);
    }
} // namespace

namespace app
{
    bool start(int core)
    {
        if ((core != 0) && (core != 1))
        {
            std::printf("[APP] invalid core %d (expected 0 or 1)\n", core);
            return false;
        }

        gCore = core;

        if (xTaskCreatePinnedToCore(appTask, "app", kAppStack, nullptr, kAppPriority,
                                    nullptr, core) != pdPASS)
        {
            std::printf("[APP] failed to create the app task\n");
            return false;
        }

        std::printf("[APP] starting on core %d\n", core);
        return true;
    }
} // namespace app
