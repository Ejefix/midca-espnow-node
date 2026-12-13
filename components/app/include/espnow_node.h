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
    explicit EspNowNode(int core);

    ~EspNowNode() = default;

    EspNowNode(const EspNowNode &) = delete;
    EspNowNode &operator=(const EspNowNode &) = delete;

    /*
     * start — create the node task on the configured core.
     *
     * Returns Ok when the task was created, otherwise the concrete failure:
     * InvalidCore, LedInitFailed, ButtonInitFailed, EspNowInitFailed,
     * TaskCreateFailed.
     */
    AppResult start();

private:
    static void taskEntry(void *arg);
    void run();

    AppResult init();
    void loop();

    int core_{0};
};
