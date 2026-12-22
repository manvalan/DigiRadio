// uses-cert: stamp-file GOLD 388E-DD1A-2553-8871
/// @file
/// JSON of the radio calibrations.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/calibration_views.hpp"
#include "api/crystal_views.hpp"

namespace api {

/// Body of POST /api/tuner/calibrate-antenna: "antcap" 0 to 128 and an
/// optional "band", FM when absent or empty. The endpoint answers every
/// refusal as "invalid_json", as the legacy firmware.
[[nodiscard]] std::expected<AntennaCalibration, ApiError>
parseAntennaCalibration(std::string_view body);

/// Answer to a saved antenna calibration.
[[nodiscard]] std::string serializeAntennaSaved(
    const AntennaCalibration& calibration);

/// Body of POST /api/tuner/xtal-measure: "frequency_khz", optional
/// "second_frequency_khz" and "interrupt". The endpoint answers every
/// refusal as "invalid_json".
[[nodiscard]] std::expected<CrystalMeasureRequest, ApiError>
parseCrystalMeasure(std::string_view body);

/// Answer to a measure.
[[nodiscard]] std::string serializeCrystalProposal(
    const CrystalProposalView& proposal);

}  // namespace api
