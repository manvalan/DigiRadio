// uses-cert: stamp-file GOLD C3B1-ACBB-C277-FD06
/// @file
/// JSON of the station search and of the band scan.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/scan_views.hpp"

namespace api {

/// Body of POST /api/tuner/scan. MissingField without a band; InvalidJson
/// for another band or a step limit outside 1 to 255, as the legacy firmware
/// names them; WrongType for a member of the wrong type.
[[nodiscard]] std::expected<ScanRequest, ApiError> parseScanRequest(
    std::string_view body);

/// Body of POST /api/tuner/scan/full. No body, {} or "fm" mean FM, as the
/// legacy firmware; "dab" is an addition. OutOfRange for another band,
/// InvalidJson for text that is not an object.
[[nodiscard]] std::expected<TunerBand, ApiError> parseBandScanRequest(
    std::string_view body);

/// Answer to POST /api/tuner/scan.
[[nodiscard]] std::string serializeScanOutcome(const ScanOutcome& outcome);

/// Answer to POST /api/tuner/scan/full: the stations and "complete".
[[nodiscard]] std::string serializeBandScan(const BandScanView& scan);

}  // namespace api
