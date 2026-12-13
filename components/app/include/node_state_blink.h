#pragma once

#include <cstdint>

#include "led_result.h" // LedResult

/*
 * node_state_blink.h — normal operating states of the node and how they look.
 *
 * These are NOT errors. Failures live in node_error_blink.h: always red and
 * always an interval code (N long + M short blinks).
 *
 * A normal state may use EITHER kind of pattern:
 *   - breath: the LED changes brightness but never goes fully off
 *             (one glance tells "alive" from "fault");
 *   - blink:  the LED flashes on/off in a series (long/short blinks).
 *
 * The patterns and the table are private to node_state_blink.cpp. Callers only
 * know the state and ask for it to be shown; they never see the pattern type.
 *
 *   Ready             green   5..15 %, 1.0 s cycle    — up and idle (breath)
 *   Registering       orange 10..50 %, 0.6 s cycle    — window open (breath)
 *   WhitelistCleared  blue    5 %, 5 long blinks      — confirmation (blink)
 *   ScanChannels      cyan    5 %, 2+2 blinks         — channel scan (blink)
 */
enum class NodeState : uint8_t
{
    Ready = 0,
    Registering,
    WhitelistCleared,
    ScanChannels
};

/* Result of showing a normal state on the LED. */
enum class NodeStateResult : uint8_t
{
    Ok = 0,
    UnknownState, // no table row for this state (new enum value not added yet)
    LedNotReady,  // LED driver is not initialised
    PriorityIgnored // a higher-priority pattern is showing right now
};

/* Apply the pattern of a normal state to the LED. */
NodeStateResult applyNodeStatePattern(NodeState state);

/* Name of the state, for logs. */
const char *nodeStateName(NodeState state);

/* Error text for logs. */
inline const char *nodeStateResultText(NodeStateResult result)
{
    switch (result)
    {
    case NodeStateResult::Ok:
        return "Ok";
    case NodeStateResult::UnknownState:
        return "UnknownState";
    case NodeStateResult::LedNotReady:
        return "LedNotReady";
    case NodeStateResult::PriorityIgnored:
        return "PriorityIgnored";
    default:
        return "Unknown";
    }
}
