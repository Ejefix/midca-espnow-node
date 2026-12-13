#include "node_state_blink.h"

#include "led_api.h" // LedPattern, LedBrightnessPattern, LedColor, LedColorPriority, ledAPI::apply

namespace
{
/*
 * NodePattern — a normal-state pattern: either brightness breathing or
 * on/off blinking. Exactly one of `breath` / `blink` is meaningful, chosen
 * by `kind`.
 *
 * Private to this file: callers only know NodeState and use
 * applyNodeStatePattern(), so the pattern type never leaks into the header.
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

/* One row of the state table. */
struct NodeStateBlink
{
    NodeState state;
    NodePattern pattern;
    const char *name;
};

/* The table: one row per normal state. */
constexpr NodeStateBlink kNodeStatePatterns[] = {
    // Up and idle: soft green breathing.
    {NodeState::Ready,
     NodePattern::breathPattern(LedColor::Green, 5, 15, 1000, LedColorPriority::One, 0),
     "Ready"},
    // The registration window is open.
    {NodeState::Registering,
     NodePattern::breathPattern(LedColor::Orange, 10, 50, 600, LedColorPriority::Two, 1000 * 60 * 3),
     "Registering"},
    // Confirmation after the whitelist is cleared, then back to Ready.
    {NodeState::WhitelistCleared,
     NodePattern::blinkPattern(LedColor::Blue, 5, 5, 0, 300, LedColorPriority::Two, 1000),
     "WhitelistCleared"},
    // Looking for the peer over the channels.
    {NodeState::ScanChannels,
     NodePattern::blinkPattern(LedColor::Cyan, 5, 2, 2, 1000, LedColorPriority::Two, 1500),
     "ScanChannels"}
};

/* Internal lookup: nullptr when the state has no row yet. */
const NodePattern *patternFor(NodeState state)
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
} // namespace

NodeStateResult applyNodeStatePattern(NodeState state)
{
    const NodePattern *pattern = patternFor(state);
    if (pattern == nullptr)
    {
        return NodeStateResult::UnknownState;
    }

    const LedResult result = (pattern->kind == NodePattern::Kind::Breath)
                                 ? ledAPI::apply(pattern->breath)
                                 : ledAPI::apply(pattern->blink);

    switch (result)
    {
    case LedResult::Ok:
        return NodeStateResult::Ok;
    case LedResult::NotReady:
        return NodeStateResult::LedNotReady;
    case LedResult::PriorityIgnored:
        return NodeStateResult::PriorityIgnored;
    default:
        return NodeStateResult::Ok;
    }
}

const char *nodeStateName(NodeState state)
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
