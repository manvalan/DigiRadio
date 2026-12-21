// uses-cert: stamp-file GOLD 0756-024A-8F0A-C52F
/// @file
/// HTTP answer of a pin probe request.
#pragma once

#include "platform/platform_error.hpp"
#include "platform/probe_constants.hpp"

namespace platform {

/// HTTP status that reports the outcome of a probe request.
// uses-cert: stamp GOLD 969E-0CB5-5310-6247
[[nodiscard]] inline int probeHttpStatus(
    const PlatformStatus& status) noexcept
{
    if (status) {
        return kHttpOk;
    }
    if (status.error() == PlatformError::BadArgument) {
        return kHttpBadRequest;
    }
    const bool conflict = status.error() == PlatformError::Busy
        || status.error() == PlatformError::NotPowered
        || status.error() == PlatformError::OtaInProgress;
    return conflict ? kHttpConflict : kHttpServerError;
}

}  // namespace platform
