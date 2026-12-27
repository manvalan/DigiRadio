// uses-cert: stamp-file GOLD 6DE5-F777-D6DF-5CE8
/// @file
/// JSON of the tuner endpoints, as the legacy firmware writes and reads it.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/tuner_views.hpp"
#include "core/quantity.hpp"

namespace api {

/// Body of GET /api/tuner/status and of the answer to a tune request. The
/// part of the other band, or a part that is absent, is written as null.
[[nodiscard]] std::string serializeTunerStatus(const TunerStatusView &status);

/// Body of GET /api/tuner/services.
[[nodiscard]] std::string serializeServices(
    std::span<const DabServiceView> services);

/// Answer to POST /api/tuner/seek: the frequency that was reached.
[[nodiscard]] std::string serializeSeekResult(
    core::Frequency<core::kHz> reached);

/// Body of POST /api/tuner/tune. InvalidJson also for an unknown band.
/// "antcap" is a step, or "saved" for the capacitor saved for the band;
/// absent or unusable, the chip chooses (an unusable one is ignored, as
/// the legacy firmware does).
[[nodiscard]] std::expected<TuneRequest, ApiError> parseTuneRequest(
    std::string_view body);

/// Body of POST /api/tuner/play.
[[nodiscard]] std::expected<PlayRequest, ApiError> parsePlayRequest(
    std::string_view body);

/// Body of POST /api/tuner/seek. Without an object, or without a direction,
/// the seek goes up; another direction is InvalidJson.
[[nodiscard]] std::expected<SeekDirection, ApiError> parseSeekRequest(
    std::string_view body);

}  // namespace api
