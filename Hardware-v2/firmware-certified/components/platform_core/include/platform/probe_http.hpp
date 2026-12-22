// uses-cert: stamp-file GOLD 3A68-AE94-9AE1-52B0
/// @file
/// HTTP answer of a pin probe request.
#pragma once

#include "platform/platform_error.hpp"
#include "platform/probe_constants.hpp"

namespace platform {

/// True when the request was refused by the present state of the board.
// uses-cert: stamp GOLD D0A1-29FD-5D7E-E3B2
[[nodiscard]] inline bool isStateConflict(PlatformError error) noexcept
{
    return error == PlatformError::Busy || error == PlatformError::NotPowered
        || error == PlatformError::OtaInProgress
        || error == PlatformError::WriteProtected;
}

/// HTTP status that reports the outcome of a probe request.
// uses-cert: stamp GOLD 11A6-C97F-610B-81A4
[[nodiscard]] inline int probeHttpStatus(
    const PlatformStatus& status) noexcept
{
    if (status) {
        return kHttpOk;
    }
    if (status.error() == PlatformError::BadArgument) {
        return kHttpBadRequest;
    }
    return isStateConflict(status.error()) ? kHttpConflict : kHttpServerError;
}

}  // namespace platform
