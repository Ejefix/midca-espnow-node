#include "espnow_node.h"

#include <cstdio>

#include "button.h"
#include "ed25519.h"
#include "esp_mac.h"
#include "espnow.h"
#include "led.h"
#include "node_error_blink.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * EspNowNode — the node as a single object.
 *
 * bring-up order: status LED -> BOOT button -> manufacturer signature ->
 * ESP-NOW -> idle pattern. Every failure is shown on the LED with the code
 * from node_error_blink.h.
 */

namespace
{
    constexpr int kLedGpio = 48;

    /*
     * Idle: green, brightness blinks between 5 % and 15 % (never fully off).
     * periodMs is the full cycle: 500 ms at 5 %, 500 ms at 15 %.
     */
    constexpr LedBrightnessPattern kIdle{
        LedColor::Green, 5, 15, 1000, LedColorPriority::One, 0};

    /* Our deviceId: the MAC read as a little-endian uint64. */
    uint64_t ownDeviceId()
    {
        uint64_t mac = 0;
        esp_read_mac(reinterpret_cast<uint8_t *>(&mac), ESP_MAC_WIFI_STA);
        return mac;
    }
} // namespace

/*
 * init — bring up every object of the node, in the order below.
 *
 * A failure stops the chain: the LED shows its blink code (from the table) and
 * the matching AppResult is returned.
 */
AppResult EspNowNode::init(int core)
{
    if ((core != 0) && (core != 1))
    {
        std::printf("[ALERT NODE] invalid core %d (expected 0 or 1)\n", core);
        return AppResult::InvalidCore;
    }

    // 1) Status LED. If it does not come up there is nothing to blink on.
    const LedInitResult ledRes = led::init(kLedGpio, core);
    if (ledRes != LedInitResult::Ok)
    {
        std::printf("[ALERT NODE] LED: %s\n", ledInitResultText(ledRes));
        return AppResult::LedInitFailed;
    }

    // 2) BOOT button.
    const ButtonInitResult btnRes = button::init();
    if (btnRes != ButtonInitResult::Ok)
    {
        std::printf("[ALERT NODE] button: %s\n", buttonInitResultText(btnRes));
        led::apply(nodeBlinkFor(btnRes));
        return AppResult::ButtonInitFailed;
    }

    // 3) Manufacturer signature baked into this firmware.
    uint8_t signature[ed25519::kSignatureSize]{};
    const Ed25519Result sigRes = ed25519::signature(signature);
    if (sigRes != Ed25519Result::Ok)
    {
        std::printf("[ALERT NODE] signature: %s\n", ed25519ResultText(sigRes));
        led::apply(nodeBlinkFor(sigRes));
        return AppResult::SignatureFailed;
    }

    // 4) The signature must belong to THIS board.
    const uint64_t deviceId = ownDeviceId();
    const Ed25519Result verRes = ed25519::verify(deviceId, signature);
    if (verRes != Ed25519Result::Ok)
    {
        std::printf("[ALERT NODE] signature does not match this board (deviceId=%llu)\n",
                    static_cast<unsigned long long>(deviceId));
        led::apply(nodeBlinkFor(verRes));
        return AppResult::SignatureFailed;
    }

    // 5) ESP-NOW.
    const EspNowInitResult netRes = espnow::init(core);
    if (netRes != EspNowInitResult::Ok)
    {
        std::printf("[ALERT NODE] ESP-NOW: %s\n", espNowInitResultText(netRes));
        led::apply(nodeBlinkFor(netRes));
        return AppResult::EspNowInitFailed;
    }

    // 6) Everything is up: idle pattern.
    led::apply(kIdle);
    std::printf("[NODE] ready on core %d (deviceId=%llu)\n", core,
                static_cast<unsigned long long>(deviceId));
    return AppResult::Ok;
}
