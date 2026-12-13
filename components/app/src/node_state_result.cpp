#include "node_state_result.h"

const char *nodeStateResultText(NodeStateResult result)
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
