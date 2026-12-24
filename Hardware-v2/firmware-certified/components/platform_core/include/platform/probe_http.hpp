// uses-cert: stamp-file GOLD 1316-0903-2CAD-8AA6
/// @file
/// HTTP answer of a pin probe request.
#pragma once

#include "platform/platform_error.hpp"
#include "platform/probe_constants.hpp"

namespace platform {

/// True when the request was refused by the present state of the board.
// uses-cert: stamp GOLD 4185-AFD5-B5C2-1343
[[nodiscard]] inline bool isStateConflict(PlatformError error) noexcept
{
    return error == PlatformError::Busy || error == PlatformError::NotPowered
        || error == PlatformError::OtaInProgress
        || error == PlatformError::WriteProtected;
}

/// HTTP status that reports the outcome of a probe request.
// uses-cert: stamp GOLD 6C14-B687-6318-61AC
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
