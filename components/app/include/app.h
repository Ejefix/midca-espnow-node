#pragma once

#include "app_result.h"

/*
 * app — the integration layer of the ESP-NOW node.
 *
 * Wires together the auxiliary components (button, status LED) around the main
 * one (ESP-NOW). Everything runs in one application task pinned to the core
 * given to start().
 */
namespace app
{
    /*
     * start — create the node task on the given core (0 or 1).
     *
     * Returns Ok when the task was created, or the concrete failure:
     * InvalidCore, LedInitFailed, ButtonInitFailed, EspNowInitFailed,
     * TaskCreateFailed.
     */
    AppResult start(int core);
} // namespace app
