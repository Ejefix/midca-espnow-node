#pragma once

#include <cstdint>

#include "app_result.h"
#include "node_state_blink.h"

/*
 * EspNowNode — entry point of the ESP-NOW node firmware.
 *
 * A node is a whole device: ESP-NOW is the main function, the BOOT button and
 * the WS2812 status LED are auxiliary.
 *
 * Public API:
 *
 *     EspNowNode node;
 *     const AppResult res = node.init(kNodeCore);   // bring-up, once
 *     for (;;) { node.begin(); vTaskDelay(...); }   // poll, forever
 *
 * Every failure is shown on the status LED with the code from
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
     * -> normal state. A failure stops the chain, blinks its code and returns
     * the matching result.
     *
     * Returns Ok on success, or: InvalidCore, LedInitFailed,
     * ButtonInitFailed, SignatureFailed, EspNowInitFailed.
     */
    AppResult init(int core);

    /*
     * begin — one poll iteration: pump ESP-NOW and read the BOOT button.
     * Call it in a loop; it never blocks.
     */
    void begin();

private:
    /* Change the normal state; re-applying the same state is a no-op. */
    void setState(NodeState state);

    NodeState state_{NodeState::Ready};
    uint32_t stateUntil_{0}; // tick when a temporary state expires (0 = forever)
};
