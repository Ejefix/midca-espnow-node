#include "espnow_node.h"

#include <cstdio>

#include "button.h"
#include "espnow.h"
#include "led.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * EspNowNode — the node as a single object.
 *
 * bring-up order: status LED -> BOOT button -> ESP-NOW -> idle pattern.
 * Then the task only pumps espnow::begin() and waits for button events.
 */

namespace
{
    constexpr int kLedGpio = 48;
    constexpr uint32_t kLoopMs = 10;
    constexpr uint32_t kStack = 8192;
    constexpr UBaseType_t kPriority = 5;
    constexpr const char *kTaskName = "espnow-node";

    /* Idle: steady dim green (priority One = the default level). */
    constexpr LedPattern kIdle{
        LedColor::Green, 5, 0, 0, 300, LedColorPriority::One, 0};
} // namespace

EspNowNode::EspNowNode(int core) : core_(core)
{
}

AppResult EspNowNode::start()
{
    if ((core_ != 0) && (core_ != 1))
    {
        std::printf("[NODE] invalid core %d (expected 0 or 1)\n", core_);
        return AppResult::InvalidCore;
    }

    if (xTaskCreatePinnedToCore(taskEntry, kTaskName, kStack, this, kPriority,
                                nullptr, core_) != pdPASS)
    {
        std::printf("[NODE] failed to create the node task\n");
        return AppResult::TaskCreateFailed;
    }

    std::printf("[NODE] starting on core %d\n", core_);
    return AppResult::Ok;
}

void EspNowNode::taskEntry(void *arg)
{
    static_cast<EspNowNode *>(arg)->run();
}

void EspNowNode::run()
{
    if (init() != AppResult::Ok)
    {
        /* A peripheral failed: keep the alert state and stay alive. */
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
}

AppResult EspNowNode::init()
{
    if (led::init(kLedGpio, core_) != LedInitResult::Ok)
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

    const EspNowInitResult net = espnow::init(core_);
    if (net != EspNowInitResult::Ok)
    {
        std::printf("[NODE] ESP-NOW init failed: %s\n", espNowInitResultText(net));
        return AppResult::EspNowInitFailed;
    }

    led::apply(kIdle);
    std::printf("[NODE] ready on core %d\n", core_);
    return AppResult::Ok;
}

void EspNowNode::loop()
{
    espnow::begin();
}
