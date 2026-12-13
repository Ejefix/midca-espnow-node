#pragma once

#include "app_result.h"

/*
 * EspNowNode — entry point of the ESP-NOW node firmware.
 *
 * A node is a whole device: ESP-NOW is the main function, the BOOT button and
 * the WS2812 status LED are auxiliary.
 *
 * Public API (for now — bring-up only):
 *
 *     EspNowNode node;
 *     const AppResult res = node.init(kNodeCore);
 *
 * Every failure is also shown on the status LED with the code from
 * node_error_blink.h.
 */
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
     * -> idle pattern. A failure stops the chain, blinks its code and returns
     * the matching result.
     *
     * Returns Ok on success, or: InvalidCore, LedInitFailed,
     * ButtonInitFailed, SignatureFailed, EspNowInitFailed.
     */
    AppResult init(int core);
};
