#pragma once

#include "app_result.h"

/*
 * EspNowNode — entry point of the ESP-NOW node firmware.
 *
 * A node is a whole device: ESP-NOW is the main function, the BOOT button and
 * the WS2812 status LED are auxiliary. Everything runs in one task pinned to
 * the core given to the constructor.
 *
 * The consumer only needs this class:
 *
 *     EspNowNode node(kNodeCore);
 *     const AppResult res = node.start();
 *
 * The internals (the task, the bring-up order, the LED patterns) are private.
 */
class EspNowNode
{
public:
    /* core — 0 or 1, passed explicitly. */
    explicit EspNowNode()= default;

    ~EspNowNode() = default;

    EspNowNode(const EspNowNode &) = delete;
    EspNowNode &operator=(const EspNowNode &) = delete;

    
    AppResult init(int core);

private:
    
};
