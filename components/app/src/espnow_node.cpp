#include "espnow_node.h"

#include <cstdio>

#include "button.h"
#include "ed25519.h"
#include "esp_mac.h"
#include "espnow.h"
#include "led.h"
#include "node_error_blink.h"
#include "node_state_blink.h"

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

    /* Our deviceId: the MAC read as a little-endian uint64. */
    uint64_t ownDeviceId()
    {
        uint64_t mac = 0;
        esp_read_mac(reinterpret_cast<uint8_t *>(&mac), ESP_MAC_WIFI_STA);
        return mac;
    }

    /* Step marker: printed and flushed before each bring-up operation, so a
     * hang is always visible as "the last line printed". */
    void step(const char *what)
    {
        std::printf("[NODE] init: %s\n", what);
        std::fflush(stdout);
    }

    /*
     * Show a normal state: brightness blink from node_state_blink.h.
     * Safe to call on every poll iteration: led::apply() is idempotent and
     * returns PriorityIgnored while a higher-priority pattern is showing.
     */
    void showState(NodeState state)
    {
        const NodePattern *pattern = nodeStatePattern(state);
        if (pattern == nullptr)
        {
            std::printf("[NODE] state %s has no pattern\n", nodeStateName(state));
            return;
        }

        /* A normal state may be a brightness breath or an interval blink. */
        const LedResult res = (pattern->kind == NodePattern::Kind::Breath)
                                  ? led::apply(pattern->breath)
                                  : led::apply(pattern->blink);
        if (res == LedResult::NotReady)
        {
            std::printf("[NODE] state %s: LED not ready\n", nodeStateName(state));
        }
    }

    /*
     * Show an error code: red interval blink from node_error_blink.h.
     * Ok has no code (LedColor::Off) and is skipped on purpose — it is not a
     * failure and must not turn the LED off.
     */
    void showError(const LedPattern &pattern)
    {
        if (pattern.color == LedColor::Off)
        {
            return;
        }

        const LedResult res = led::apply(pattern);
        std::printf("[NODE] error %u long + %u short: apply -> %s\n",
                    static_cast<unsigned>(pattern.longBlinks),
                    static_cast<unsigned>(pattern.shortBlinks),
                    ledResultText(res));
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
    step("LED");
    const LedInitResult ledRes = led::init(kLedGpio, core);
    if (ledRes != LedInitResult::Ok)
    {
        std::printf("[ALERT NODE] LED: %s\n", ledInitResultText(ledRes));
        return AppResult::LedInitFailed;
    }

    // 2) BOOT button.
    step("button");
    const ButtonInitResult btnRes = button::init();
    if (btnRes != ButtonInitResult::Ok)
    {
        std::printf("[ALERT NODE] button: %s\n", buttonInitResultText(btnRes));
        showError(nodeBlinkFor(btnRes));
        return AppResult::ButtonInitFailed;
    }

    // 3) Manufacturer signature baked into this firmware.
    step("signature read");
    uint8_t signature[ed25519::kSignatureSize]{};
    const Ed25519Result sigRes = ed25519::signature(signature);
    if (sigRes != Ed25519Result::Ok)
    {
        std::printf("[ALERT NODE] signature: %s\n", ed25519ResultText(sigRes));
        showError(nodeBlinkFor(sigRes));
        return AppResult::SignatureFailed;
    }

    // 4) The signature must belong to THIS board.
    step("signature verify");
    const uint64_t deviceId = ownDeviceId();
    const Ed25519Result verRes = ed25519::verify(deviceId, signature);
    if (verRes != Ed25519Result::Ok)
    {
        std::printf("[ALERT NODE] signature does not match this board (deviceId=%llu)\n",
                    static_cast<unsigned long long>(deviceId));
        showError(nodeBlinkFor(verRes));
        return AppResult::SignatureFailed;
    }

    // 5) ESP-NOW.
    step("ESP-NOW");

    const EspNowInitResult netRes = espnow::init(core);
    if (netRes != EspNowInitResult::Ok)
    {
        std::printf("[ALERT NODE] ESP-NOW: %s\n", espNowInitResultText(netRes));
        showError(nodeBlinkFor(netRes));
        return AppResult::EspNowInitFailed;
    }

    // 6) Everything is up: normal operating state (green breathing).
    step("ready");
    showState(NodeState::Ready);
    std::printf("[NODE] ready on core %d (deviceId=%llu)\n", core,
                static_cast<unsigned long long>(deviceId));
    return AppResult::Ok;
}

/*
 * begin — one poll iteration. Never blocks, so it is safe to call from the
 * main loop: pump the ESP-NOW dispatcher, then read the button.
 */
void EspNowNode::begin()
{
    /* Idempotent: while a higher-priority state is showing this is ignored,
     * after it expires Ready is applied again by itself. */
    showState(NodeState::Ready);

    espnow::begin();

    switch (button::event())
    {
    case InputEvent::OneClick:
        /* not wired yet */
        break;

    case InputEvent::TwoClicks:
        espnow::scanChannels();
        showState(NodeState::ScanChannels);
        break;

    case InputEvent::ThreeClicks:
        /* not wired yet */
        break;

    case InputEvent::FourClicks:
        break;

    case InputEvent::FiveClicks:
        /* Clear the whitelist and confirm it on the LED. */
        espnow::clearWhitelist();
        showState(NodeState::WhitelistCleared);
        break;

    case InputEvent::LongPress:
    {
        /* Open the registration window. */
        const EspNowInitResult netRes = espnow::registerESP();
        if (netRes != EspNowInitResult::Ok)
        {
            std::printf("[ALERT NODE] register: %s\n", espNowInitResultText(netRes));
            showError(nodeBlinkFor(netRes));
        }
        else
        {
            showState(NodeState::Registering);
        }
        break;
    }

    default:
        break;
    }
}
