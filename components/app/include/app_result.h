#pragma once
#include <cstdint>

/*
 * AppResult — result of starting the ESP-NOW node.
 *
 * Ok == 0; every other value names a concrete failure.
 */
enum class AppResult : uint8_t
{
    Ok = 0,
    InvalidCore,       // core is not 0 or 1
    LedInitFailed,     // the status LED did not come up
    ButtonInitFailed,  // the BOOT button did not come up
    SignatureFailed,   // the manufacturer signature is missing or wrong
    EspNowInitFailed,  // ESP-NOW did not come up
    TaskCreateFailed   // the node task could not be created
};

/* Error text for logs. */
inline const char *appResultText(AppResult result)
{
    switch (result)
    {
    case AppResult::Ok:
        return "Ok";
    case AppResult::InvalidCore:
        return "InvalidCore";
    case AppResult::LedInitFailed:
        return "LedInitFailed";
    case AppResult::ButtonInitFailed:
        return "ButtonInitFailed";
    case AppResult::SignatureFailed:
        return "SignatureFailed";
    case AppResult::EspNowInitFailed:
        return "EspNowInitFailed";
    case AppResult::TaskCreateFailed:
        return "TaskCreateFailed";
    default:
        return "Unknown";
    }
}
