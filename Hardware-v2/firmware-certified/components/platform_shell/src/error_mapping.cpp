// uses-cert: stamp-file GOLD 9AC5-A0B7-9434-E69C
/// @file
/// Translation of ESP-IDF results into the board results.

#include "platform_shell/error_mapping.hpp"

#include <cstddef>
#include <expected>

#include "platform/platform_error.hpp"
#include "platform_shell/esp_code_constants.hpp"

namespace platform_shell {

// uses-cert: stamp GOLD 34D6-42B9-D15A-6F31
platform::PlatformError toPlatformError(int espCode) noexcept
{
    auto error = platform::PlatformError::Driver;
    switch (espCode) {
    case kEspCodeTimeout:
        error = platform::PlatformError::Timeout;
        break;
    case kEspCodeNotFound:
        error = platform::PlatformError::Nack;
        break;
    case kEspCodeInvalidArg:
        error = platform::PlatformError::BadArgument;
        break;
    case kEspCodeInvalidState:
        error = platform::PlatformError::Busy;
        break;
    default:
        break;
    }
    return error;
}

// uses-cert: stamp GOLD A785-4B34-B2F7-72DF
platform::PlatformError classifyFailedTransfer(
    int transferCode, int probeCode) noexcept
{
    if (transferCode != kEspCodeInvalidResponse) {
        return toPlatformError(transferCode);
    }
    if (probeCode == kEspCodeOk) {
        return platform::PlatformError::Driver;
    }
    return toPlatformError(probeCode);
}

// uses-cert: stamp GOLD 61C9-8846-63F2-E9DC
platform::PlatformStatus statusOf(int espCode) noexcept
{
    if (espCode != kEspCodeOk) {
        return std::unexpected(toPlatformError(espCode));
    }
    return {};
}

// uses-cert: stamp GOLD FADC-6F9B-A1DD-8604
platform::PlatformResult<std::size_t> sentBytes(int count) noexcept
{
    if (count < 0) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return static_cast<std::size_t>(count);
}

// uses-cert: stamp GOLD 1103-6AF8-BA1A-B7B4
platform::PlatformResult<std::size_t> receivedBytes(int count) noexcept
{
    if (count == 0) {
        return std::unexpected(platform::PlatformError::Timeout);
    }
    return sentBytes(count);
}

}  // namespace platform_shell
