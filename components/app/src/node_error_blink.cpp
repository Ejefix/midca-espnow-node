#include "node_error_blink.h"

#include <cstddef>

namespace
{
/*
 * Code layout: LONG blinks = subsystem, SHORT blinks = reason inside it.
 * See node_error_blink.h for the public description.
 */
enum class NodeErrorGroup : uint8_t
{
    Node = 1,
    Led = 2,
    Button = 3,
    EspNow = 4,
    Ed25519 = 5,
    Voice = 6
};

template <typename ErrorType>
struct NodeErrorBlink
{
    ErrorType error;      // the exact enum value
    NodeErrorGroup group; // -> LONG blinks
    uint8_t code;         // -> SHORT blinks
    const char *name;     // "Enum::Value", for logs
};

/* The pattern for one code. */
constexpr LedPattern nodeBlinkPattern(NodeErrorGroup group, uint8_t code)
{
    return LedPattern{LedColor::Red, 50, static_cast<uint8_t>(group), code,
                      300, LedColorPriority::Five, 0};
}

/* Find the pattern for an error; LedColor::Off when there is no code (Ok). */
template <typename ErrorType, std::size_t N>
LedPattern nodeBlinkFor(const NodeErrorBlink<ErrorType> (&table)[N], ErrorType error)
{
    for (const NodeErrorBlink<ErrorType> &row : table)
    {
        if (row.error == error)
        {
            return nodeBlinkPattern(row.group, row.code);
        }
    }

    return LedPattern{}; // Off — no code
}

// ---------------------------------------------------------------------------
// 1 long — the node itself
// ---------------------------------------------------------------------------
constexpr NodeErrorBlink<AppResult> kAppErrorBlinks[] = {
    {AppResult::InvalidCore,
     NodeErrorGroup::Node, 1, "AppResult::InvalidCore"},

    {AppResult::TaskCreateFailed,
     NodeErrorGroup::Node, 2, "AppResult::TaskCreateFailed"},

    /* The node-level signature state; the exact detail (1..3 below) is shown
     * instead whenever it is known. */
    {AppResult::SignatureFailed,
     NodeErrorGroup::Ed25519, 4, "AppResult::SignatureFailed"},
};

// ---------------------------------------------------------------------------
// 2 long — LED
// ---------------------------------------------------------------------------
constexpr NodeErrorBlink<LedInitResult> kLedErrorBlinks[] = {
    {LedInitResult::PinConfigFailed,
     NodeErrorGroup::Led, 1, "LedInitResult::PinConfigFailed"},
    {LedInitResult::RmtCreateFailed,
     NodeErrorGroup::Led, 2, "LedInitResult::RmtCreateFailed"},
    {LedInitResult::LedTaskCreateFailed,
     NodeErrorGroup::Led, 3, "LedInitResult::LedTaskCreateFailed"},
    {LedInitResult::CoreError,
     NodeErrorGroup::Led, 4, "LedInitResult::CoreError"},
};

/* Runtime failures of ledAPI::apply() — a separate enum, so a separate table. */
constexpr NodeErrorBlink<LedResult> kLedApplyErrorBlinks[] = {
    {LedResult::NotReady,
     NodeErrorGroup::Led, 5, "LedResult::NotReady"},
};

// ---------------------------------------------------------------------------
// 3 long — BUTTON
// ---------------------------------------------------------------------------
constexpr NodeErrorBlink<ButtonInitResult> kButtonErrorBlinks[] = {
    {ButtonInitResult::PinConfigFailed,
     NodeErrorGroup::Button, 1, "ButtonInitResult::PinConfigFailed"},
};

// ---------------------------------------------------------------------------
// 4 long — ESP-NOW
// ---------------------------------------------------------------------------
constexpr NodeErrorBlink<EspNowInitResult> kEspNowErrorBlinks[] = {
    {EspNowInitResult::WifiNvsFailed,
     NodeErrorGroup::EspNow, 1, "EspNowInitResult::WifiNvsFailed"},
    {EspNowInitResult::WifiNetifFailed,
     NodeErrorGroup::EspNow, 2, "EspNowInitResult::WifiNetifFailed"},
    {EspNowInitResult::WifiInitFailed,
     NodeErrorGroup::EspNow, 3, "EspNowInitResult::WifiInitFailed"},
    {EspNowInitResult::WifiStartFailed,
     NodeErrorGroup::EspNow, 4, "EspNowInitResult::WifiStartFailed"},
    {EspNowInitResult::WifiChannelFailed,
     NodeErrorGroup::EspNow, 5, "EspNowInitResult::WifiChannelFailed"},
    {EspNowInitResult::EspNowInitFailed,
     NodeErrorGroup::EspNow, 6, "EspNowInitResult::EspNowInitFailed"},
    {EspNowInitResult::EspNowPeerFailed,
     NodeErrorGroup::EspNow, 7, "EspNowInitResult::EspNowPeerFailed"},
    {EspNowInitResult::EspNowSendFailed,
     NodeErrorGroup::EspNow, 8, "EspNowInitResult::EspNowSendFailed"},
    {EspNowInitResult::CoreError,
     NodeErrorGroup::EspNow, 9, "EspNowInitResult::CoreError"},
    {EspNowInitResult::StorageFailed,
     NodeErrorGroup::EspNow, 10, "EspNowInitResult::StorageFailed"},
};

// ---------------------------------------------------------------------------
// 5 long — Ed25519
// ---------------------------------------------------------------------------
constexpr NodeErrorBlink<Ed25519Result> kEd25519ErrorBlinks[] = {
    {Ed25519Result::BadArgument,
     NodeErrorGroup::Ed25519, 1, "Ed25519Result::BadArgument"},
    {Ed25519Result::SignatureMissing,
     NodeErrorGroup::Ed25519, 2, "Ed25519Result::SignatureMissing"},
    {Ed25519Result::SignatureInvalid,
     NodeErrorGroup::Ed25519, 3, "Ed25519Result::SignatureInvalid"},
};

/*
 * Reserved: 6 long — VOICE. The node has no voice component, so these rows are
 * not compiled in. They are listed here so the numbering is complete:
 *
 *   1 I2sCreateFailed          5 WakeModelMissing        9 CommandCreateFailed
 *   2 I2sConfigFailed          6 AfeConfigFailed        10 CommandBufferAllocFailed
 *   3 I2sEnableFailed          7 AfeCreateFailed        11 TaskCreateFailed
 *   4 ModelPartitionMissing    8 FeedBufferAllocFailed  12 CoreError
 */
} // namespace

LedPattern nodeBlinkFor(AppResult error)
{
    return nodeBlinkFor(kAppErrorBlinks, error);
}

LedPattern nodeBlinkFor(LedInitResult error)
{
    return nodeBlinkFor(kLedErrorBlinks, error);
}

LedPattern nodeBlinkFor(LedResult error)
{
    return nodeBlinkFor(kLedApplyErrorBlinks, error);
}

LedPattern nodeBlinkFor(ButtonInitResult error)
{
    return nodeBlinkFor(kButtonErrorBlinks, error);
}

LedPattern nodeBlinkFor(EspNowInitResult error)
{
    return nodeBlinkFor(kEspNowErrorBlinks, error);
}

LedPattern nodeBlinkFor(Ed25519Result error)
{
    return nodeBlinkFor(kEd25519ErrorBlinks, error);
}
