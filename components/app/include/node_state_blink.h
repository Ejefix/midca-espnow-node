#pragma once

#include <cstddef>

#include "led.h" // LedBrightnessPattern, LedColor, LedColorPriority

/*
 * node_state_blink.h — normal operating states of the node and how they look.
 *
 * These are NOT errors. Failures live in node_error_blink.h: always red and
 * always an interval code (N long + M short blinks).
 *
 * Normal states use a BRIGHTNESS blink instead: the LED changes brightness but
 * never goes fully off. One glance tells "alive" from "fault".
 *
 *   Ready             green  5 %..15 %, 1.0 s cycle — up and idle
 *   Registering       blue  10 %..50 %, 0.6 s cycle — registration window open
 *   WhitelistCleared  red    5 %..60 %, 0.4 s cycle — confirmation, 2 s
 *
 * periodMs is the full cycle (half of it per brightness level), durationMs == 0
 * means "keep until replaced".
 */

enum class NodeState : uint8_t
{
    Ready = 0,
    Registering,
    WhitelistCleared,
    ScanChannels
};

struct NodeStateBlink
{
    NodeState state;
    LedBrightnessPattern pattern;
    const char *name;
};

/* The table: one row per normal state. */
constexpr NodeStateBlink kNodeStatePatterns[] = {
    // Up and idle: soft green breathing.
    {NodeState::Ready,
     LedBrightnessPattern{LedColor::Green, 5, 15, 1000, LedColorPriority::One, 0},
     "Ready"},
    // The registration window is open.
    {NodeState::Registering,
     LedBrightnessPattern{LedColor::Orange, 10, 50, 600, LedColorPriority::Two, 1000 * 60 * 3},
     "Registering"},
    // Confirmation after the whitelist is cleared, then back to Ready.
    {NodeState::WhitelistCleared,
     LedBrightnessPattern{LedColor::Blue, 5, 40, 200, LedColorPriority::Two, 1000},
     "WhitelistCleared"},
    {NodeState::Ready,
     LedBrightnessPattern{LedColor::Cyan, 5, 15, 1000, LedColorPriority::Two, 1500},
     "ScanChannels"}
};

/*
 * nodeStatePattern — the pattern for a normal state.
 * Every state has a row, so the result is never nullptr in practice; the check
 * is kept so a new enum value cannot crash the firmware.
 */
inline const LedBrightnessPattern *nodeStatePattern(NodeState state)
{
    for (const NodeStateBlink &row : kNodeStatePatterns)
    {
        if (row.state == state)
        {
            return &row.pattern;
        }
    }

    return nullptr;
}

/* Name of the state, for logs. */
inline const char *nodeStateName(NodeState state)
{
    for (const NodeStateBlink &row : kNodeStatePatterns)
    {
        if (row.state == state)
        {
            return row.name;
        }
    }

    return "Unknown";
}
