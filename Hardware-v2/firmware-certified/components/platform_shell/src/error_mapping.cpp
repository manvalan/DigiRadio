// uses-cert: stamp-file GOLD 999F-3DAB-5C30-F5FE
/// @file
/// Translation of ESP-IDF results into the board results.

#include "platform_shell/error_mapping.hpp"

#include <cstddef>
#include <expected>

#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "platform_shell/esp_code_constants.hpp"

namespace platform_shell {

// uses-cert: stamp GOLD 13B4-AF57-8473-9A90
platform::PlatformError toPlatformError(EspCode espCode) noexcept
{
    auto error = platform::PlatformError::Driver;
    switch (espCode) {
    case EspCode::Timeout:
        error = platform::PlatformError::Timeout;
        break;
    case EspCode::NotFound:
        error = platform::PlatformError::Nack;
        break;
    case EspCode::InvalidArg:
        error = platform::PlatformError::BadArgument;
        break;
    case EspCode::InvalidState:
        error = platform::PlatformError::Busy;
        break;
    default:
        break;
    }
    return error;
}

// uses-cert: stamp GOLD 5229-3E9C-0FE9-2EF0
platform::PlatformError classifyFailedTransfer(
    EspCode transferCode, EspCode probeCode) noexcept
{
    if (transferCode != EspCode::InvalidResponse) {
        return toPlatformError(transferCode);
    }
    if (probeCode == EspCode::Ok) {
        return platform::PlatformError::Driver;
    }
    return toPlatformError(probeCode);
}

// uses-cert: stamp GOLD 96FB-B849-FDBA-8D63
platform::PlatformStatus statusOf(EspCode espCode) noexcept
{
    if (espCode != EspCode::Ok) {
        return std::unexpected(toPlatformError(espCode));
    }
    return {};
}

// uses-cert: stamp GOLD 045B-6B0C-8E9D-CCDF
platform::PlatformResult<core::Size<core::bytes>> sentBytes(
    std::int32_t count) noexcept
{
    if (count < 0) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return core::Size<core::bytes>(count);
}

// uses-cert: stamp GOLD 2902-8D40-51B9-48B9
platform::PlatformResult<core::Size<core::bytes>> receivedBytes(
    std::int32_t count) noexcept
{
    if (count == 0) {
        return std::unexpected(platform::PlatformError::Timeout);
    }
    return sentBytes(count);
}

}  // namespace platform_shell
