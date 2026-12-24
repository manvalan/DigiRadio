// uses-cert: stamp-file GOLD 5ED8-4F40-E59C-95CA
/// @file
/// Translation of ESP-IDF results into the board results.

#include "platform_shell/error_mapping.hpp"

#include <cstddef>
#include <expected>

#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "platform_shell/esp_code_constants.hpp"

namespace platform_shell {

// uses-cert: stamp GOLD E8A4-90BE-8160-F6A3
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

// uses-cert: stamp GOLD 306E-7353-6DC7-97C4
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

// uses-cert: stamp GOLD 4A8D-388C-ABEF-7200
platform::PlatformStatus statusOf(EspCode espCode) noexcept
{
    if (espCode != EspCode::Ok) {
        return std::unexpected(toPlatformError(espCode));
    }
    return {};
}

// uses-cert: stamp GOLD 7BAA-312B-AC3B-B12B
platform::PlatformResult<core::Size<core::bytes>> sentBytes(
    std::int32_t count) noexcept
{
    if (count < 0) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return core::Size<core::bytes>(count);
}

// uses-cert: stamp GOLD E5AC-703E-02A2-11BF
platform::PlatformResult<core::Size<core::bytes>> receivedBytes(
    std::int32_t count) noexcept
{
    if (count == 0) {
        return std::unexpected(platform::PlatformError::Timeout);
    }
    return sentBytes(count);
}

}  // namespace platform_shell
