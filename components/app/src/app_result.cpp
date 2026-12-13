#include "app_result.h"

const char *appResultText(AppResult result)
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
