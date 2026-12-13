#include "app.h"

#include <cstdio>

#include "button.h"
#include "espnow.h"
#include "led.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * Integration layer: ESP-NOW is the main function; the button and the status
 * LED are auxiliary. Everything runs on the core passed to app::start().
 */

namespace
{
    constexpr int kLedGpio = 48;
    constexpr uint32_t kLoopMs = 10;
    constexpr uint32_t kAppStack = 8192;
    constexpr UBaseType_t kAppPriority = 5;

    // Idle: steady dim green (priority One = the default level).
    constexpr LedPattern kIdle{
        LedColor::Green, 5, 0, 0, 300, LedColorPriority::One, 0};

    // The core the node task runs on; ESP-NOW inherits it.
    int gCore = 0;

    AppResult init()
    {
        if (led::init(kLedGpio, gCore) != LedInitResult::Ok)
        {
            std::printf("[NODE] LED init failed\n");
            return AppResult::LedInitFailed;
        }

        const ButtonInitResult btn = button::init();
        if (btn != ButtonInitResult::Ok)
        {
            std::printf("[NODE] button init failed: %s\n", buttonInitResultText(btn));
            return AppResult::ButtonInitFailed;
        }

        const EspNowInitResult net = espnow::init(gCore);
        if (net != EspNowInitResult::Ok)
        {
            std::printf("[NODE] ESP-NOW init failed: %s\n", espNowInitResultText(net));
            return AppResult::EspNowInitFailed;
        }

        led::apply(kIdle);
        std::printf("[NODE] ready on core %d\n", gCore);
        return AppResult::Ok;
    }

    void loop()
    {
        espnow::begin();
    }

    void appTask(void *)
    {
        if (init() != AppResult::Ok)
        {
            // A peripheral failed: keep the alert state and stop.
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
    AppResult start(int core)
    {
        if ((core != 0) && (core != 1))
        {
            std::printf("[NODE] invalid core %d (expected 0 or 1)\n", core);
            return AppResult::InvalidCore;
        }

        gCore = core;

        if (xTaskCreatePinnedToCore(appTask, "app", kAppStack, nullptr, kAppPriority,
                                    nullptr, core) != pdPASS)
        {
            std::printf("[NODE] failed to create the app task\n");
            return AppResult::TaskCreateFailed;
        }

        std::printf("[NODE] starting on core %d\n", core);
        return AppResult::Ok;
    }
} // namespace app
