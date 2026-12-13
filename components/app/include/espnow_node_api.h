#pragma once

#include "app_result.h"

/*
 * espnow_node_api.h — public API of the ESP-NOW node (facade of the app
 * component).
 *
 * Inside the component there is the EspNowNode class; outside only free
 * functions in namespace espnowNodeAPI are visible. The node object itself is
 * hidden in espnow_node_api.cpp, exactly like ledAPI hides the LED driver.
 *
 *     const AppResult res = espnowNodeAPI::init(kNodeCore); // bring-up, once
 *     for (;;) { espnowNodeAPI::begin(); vTaskDelay(...); } // poll, forever
 *
 * A repeated init() recreates the node (like ledAPI::init() recreates the
 * driver). Failure codes are shown on the status LED; see node_error_blink.h.
 * Normal states use a brightness breath or an interval blink; see
 * node_state_blink.h.
 *
 * Precondition: begin() may only be called after init() returned Ok. Calling
 * it before init() is a programming error and stops the firmware with a message
 * in the log instead of silently doing nothing.
 */
namespace espnowNodeAPI
{
/*
 * init — bring up every object of the node on the given core (0 or 1).
 *
 * Order: status LED -> BOOT button -> manufacturer signature -> ESP-NOW
 * -> normal state. A failure stops the chain, blinks its code and returns the
 * matching result.
 */
AppResult init(int core);

/* begin — one poll iteration: show the normal state, pump ESP-NOW and read
 * the BOOT button. Never blocks. */
void begin();
} // namespace espnowNodeAPI
