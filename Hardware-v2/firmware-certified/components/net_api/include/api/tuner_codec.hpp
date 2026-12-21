// uses-cert: stamp-file GOLD 1DFA-A451-9AAF-BE9A
/// @file
/// JSON of the tuner endpoints, as the legacy firmware writes and reads it.
#pragma once

#include <cstdint>
#include <span>
#include <string>

#include "api/tuner_views.hpp"

namespace api {

/// Body of GET /api/tuner/status and of the answer to a tune request. The
/// part of the other band, or a part that is absent, is written as null.
[[nodiscard]] std::string serializeTunerStatus(const TunerStatusView &status);

/// Body of GET /api/tuner/services.
[[nodiscard]] std::string serializeServices(
    std::span<const DabServiceView> services);

/// Answer to POST /api/tuner/seek: the frequency that was reached.
[[nodiscard]] std::string serializeSeekResult(std::uint32_t frequencyKhz);

}  // namespace api
