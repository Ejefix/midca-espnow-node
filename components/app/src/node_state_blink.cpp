#include "node_state_blink.h"

namespace
{
/*
 * One row of the state table. Private to this file: the public header only
 * exposes NodePattern and the lookup functions.
 */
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
} // namespace

const NodePattern *nodeStatePattern(NodeState state)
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

LedResult applyNodeStatePattern(NodeState state)
{
    const NodePattern *pattern = nodeStatePattern(state);
    if (pattern == nullptr)
    {
        return LedResult::NotReady;
    }

    return (pattern->kind == NodePattern::Kind::Breath) ? led::apply(pattern->breath)
                                                        : led::apply(pattern->blink);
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
