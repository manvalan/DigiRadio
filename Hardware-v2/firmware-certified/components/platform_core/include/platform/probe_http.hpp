// uses-cert: stamp-file GOLD A807-0245-BFDC-FAEB
/// @file
/// HTTP answer of a pin probe request.
#pragma once

#include "platform/platform_error.hpp"
#include "platform/probe_constants.hpp"

namespace platform {

/// HTTP status that reports the outcome of a probe request.
// uses-cert: stamp GOLD CBB3-9D0C-CE4A-F115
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
        || status.error() == PlatformError::NotPowered;
    return conflict ? kHttpConflict : kHttpServerError;
}

}  // namespace platform
