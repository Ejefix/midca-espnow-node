#include "app.h"

#include <cstdio>

#include "button.h"
#include "ed25519.h"
#include "espnow.h"
#include "led.h"

#include "esp_mac.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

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

    // Idle: steady dim green (priority One = the default level).
    constexpr LedPattern kIdle{
        LedColor::Green, 5, 0, 0, 300, LedColorPriority::One, 0};

    // Registration window opened from the button.
    constexpr LedPattern kRegistering{
        LedColor::Blue, 30, 0, 1, 300, LedColorPriority::Two, 3000};

    // The whitelist has been cleared.
    constexpr LedPattern kWhitelistCleared{
        LedColor::Red, 50, 0, 3, 300, LedColorPriority::Two, 2000};

    // The board is not authorized (wrong or missing signature).
    constexpr LedPattern kSignatureAlert{
        LedColor::Red, 50, 0, 1, 300, LedColorPriority::Five, 0};

    // The core the node task runs on; ESP-NOW inherits it via xPortGetCoreID().
    int gCore = 0;

    // Local deviceId: MAC as a little-endian uint64, as in get_mac_ESP().
    uint64_t ownDeviceId()
    {
        uint64_t mac = 0;
        esp_efuse_mac_get_default(reinterpret_cast<uint8_t *>(&mac));
        return mac;
    }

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

        const uint64_t id = ownDeviceId();
        uint8_t sig[ed25519::kSignatureSize];

        if (!ed25519::signature(sig))
        {
            std::printf("[ALERT] manufacturer signature is missing\n");
            led::apply(kSignatureAlert);
            return false;
        }

        if (!ed25519::verify(id, sig))
        {
            std::printf("[ALERT] signature does not match this board (deviceId=%llu)\n",
                        static_cast<unsigned long long>(id));
            led::apply(kSignatureAlert);
            return false;
        }

        if (!espnow::init())
        {
            std::printf("[APP] ESP-NOW init failed\n");
            return false;
        }

        led::apply(kIdle);
        std::printf("[APP] ready on core %d, deviceId=%llu\n",
                    gCore, static_cast<unsigned long long>(id));
        return true;
    }

    void loop()
    {
        espnow::begin();

        // Once in a while, report how much of the app task stack is still free.
        // The components have their own tasks/stacks; this is our stack budget.
        static TickType_t lastReport = 0;
        if ((xTaskGetTickCount() - lastReport) > pdMS_TO_TICKS(30000))
        {
            lastReport = xTaskGetTickCount();
            std::printf("[APP] stack min free: %u bytes, heap free: %u bytes\n",
                        static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr) * sizeof(StackType_t)),
                        static_cast<unsigned>(esp_get_free_heap_size()));
        }

        switch (button::event())
        {
        case InputEvent::OneClick:
            std::printf("[APP] registration window\n");
            if (espnow::registerESP())
            {
                led::apply(kRegistering);
            }
            break;

        case InputEvent::ThreeClicks:
            std::printf("[APP] whitelist cleared\n");
            espnow::clearWhitelist();
            led::apply(kWhitelistCleared);
            break;

        case InputEvent::LongPress:
            std::printf("[APP] long press\n");
            break;

        default:
            break;
        }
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
