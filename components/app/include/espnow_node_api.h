#pragma once

#include "app_result.h"

/*
 * EspNowNode — entry point of the ESP-NOW node firmware.
 *
 * A node is a whole device: ESP-NOW is the main function, the BOOT button and
 * the WS2812 status LED are auxiliary.
 *
 * Public API:
 *
 *     espnowNodeAPI::EspNowNode node;
 *     const AppResult res = node.init(kNodeCore);   // bring-up, once
 *     for (;;) { node.begin(); vTaskDelay(...); }   // poll, forever
 *
 * Failure codes are shown on the status LED; see node_error_blink.h.
 * Normal states are shown as a brightness blink; see node_state_blink.h.
 * ledAPI::apply() is idempotent and honours priorities, so the node keeps no
 * LED state of its own.
 */
namespace espnowNodeAPI
{

class EspNowNode
{
public:
    EspNowNode() = default;

    ~EspNowNode() = default;

    EspNowNode(const EspNowNode &) = delete;
    EspNowNode &operator=(const EspNowNode &) = delete;

    /*
     * init — bring up every object of the node on the given core (0 or 1).
     *
     * Order: status LED -> BOOT button -> manufacturer signature -> ESP-NOW
     * -> normal state. A failure stops the chain, blinks its code and returns
     * the matching result.
     *
     * Returns Ok on success, or: InvalidCore, LedInitFailed,
     * ButtonInitFailed, SignatureFailed, EspNowInitFailed.
     */
    AppResult init(int core);

    /*
     * begin — one poll iteration: show the normal state, pump ESP-NOW and
     * read the BOOT button. Never blocks.
     */
    void begin();
};

} // namespace espnowNodeAPI
