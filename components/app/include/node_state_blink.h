#pragma once

#include <cstdint>

#include "led.h" // LedBrightnessPattern, LedPattern, LedColor, LedColorPriority, LedResult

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
 * NodePattern keeps both variants in one row, so a state table can mix them
 * without duplicating the table or the lookup code.
 *
 *   Ready             green   5..15 %, 1.0 s cycle    — up and idle (breath)
 *   Registering       orange 10..50 %, 0.6 s cycle    — window open (breath)
 *   WhitelistCleared  blue    5 %, 5 long blinks      — confirmation (blink)
 *   ScanChannels      cyan    5 %, 2+2 blinks         — channel scan (blink)
 *
 * For breath: periodMs is the full cycle (half per brightness level),
 *             durationMs == 0 means "keep until replaced".
 * For blink:  timeMs is the long-on time (short = timeMs / 3),
 *             durationMs == 0 means "keep until replaced".
 *
 * The table itself and the lookups live in node_state_blink.cpp: this header
 * only declares the public API.
 */
enum class NodeState : uint8_t
{
    Ready = 0,
    Registering,
    WhitelistCleared,
    ScanChannels
};

/*
 * NodePattern — a normal-state pattern: either brightness breathing or
 * on/off blinking. Exactly one of `breath` / `blink` is meaningful, chosen
 * by `kind`; use the breathPattern()/blinkPattern() helpers to build rows.
 */
struct NodePattern
{
    enum class Kind : uint8_t
    {
        Breath = 0,
        Blink
    };

    Kind kind{Kind::Breath};
    LedBrightnessPattern breath{};
    LedPattern blink{};

    static constexpr NodePattern breathPattern(LedColor color, uint8_t brightnessLow,
                                               uint8_t brightnessHigh, uint32_t periodMs,
                                               LedColorPriority priority, uint32_t durationMs)
    {
        return NodePattern{Kind::Breath,
                           LedBrightnessPattern{color, brightnessLow, brightnessHigh,
                                                periodMs, priority, durationMs},
                           LedPattern{}};
    }

    static constexpr NodePattern blinkPattern(LedColor color, uint8_t brightness,
                                              uint8_t longBlinks, uint8_t shortBlinks,
                                              uint32_t timeMs, LedColorPriority priority,
                                              uint32_t durationMs)
    {
        return NodePattern{Kind::Blink,
                           LedBrightnessPattern{},
                           LedPattern{color, brightness, longBlinks, shortBlinks,
                                      timeMs, priority, durationMs}};
    }
};

/*
 * nodeStatePattern — the pattern for a normal state.
 * Every state has a row, so the result is never nullptr in practice; the check
 * is kept so a new enum value cannot crash the firmware.
 */
const NodePattern *nodeStatePattern(NodeState state);

/* Apply the pattern of a normal state to the LED. */
LedResult applyNodeStatePattern(NodeState state);

/* Name of the state, for logs. */
const char *nodeStateName(NodeState state);
