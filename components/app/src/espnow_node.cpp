#include "espnow_node.h"

#include <cstdio>

#include "esp_event.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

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

    /* Show a normal state: brightness blink from node_state_blink.h. */
    void showState(NodeState state)
    {
        const LedBrightnessPattern *pattern = nodeStatePattern(state);
        if (pattern == nullptr)
        {
            std::printf("[NODE] state %s has no pattern\n", nodeStateName(state));
            return;
        }

        const LedResult res = led::apply(*pattern);
        std::printf("[NODE] state %s: apply -> %s\n", nodeStateName(state),
                    ledResultText(res));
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

    // ---- TEMP PROBE: locate the hang inside the Wi-Fi bring-up ----
    std::printf("[NODE] free heap: %u\n", static_cast<unsigned>(esp_get_free_heap_size()));
    std::fflush(stdout);

    step("probe nvs");
    std::printf("[NODE] probe nvs: %s\n", esp_err_to_name(nvs_flash_init()));
    std::fflush(stdout);

    step("probe netif");
    std::printf("[NODE] probe netif: %s\n", esp_err_to_name(esp_netif_init()));
    std::fflush(stdout);

    step("probe event loop");
    std::printf("[NODE] probe event: %s\n", esp_err_to_name(esp_event_loop_create_default()));
    std::fflush(stdout);

    step("probe wifi sta");
    esp_netif_create_default_wifi_sta();
    std::fflush(stdout);

    step("probe wifi init");
    {
        wifi_init_config_t probeCfg = WIFI_INIT_CONFIG_DEFAULT();
        const esp_err_t probeErr = esp_wifi_init(&probeCfg);
        std::printf("[NODE] probe wifi: %s\n", esp_err_to_name(probeErr));
        std::fflush(stdout);
    }
    // ---- END TEMP PROBE ----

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
