// uses-cert: stamp-file GOLD 44B3-6BB6-9E49-8397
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

/// Body of POST /api/tuner/xtal-calibrate: "xtal_freq_hz", "ibias" and
/// "ctun", all three, repeating the proposal that is confirmed.
[[nodiscard]] std::expected<CrystalChange, ApiError> parseCrystalChange(
    std::string_view body);

/// Answer to a calibration applied.
[[nodiscard]] std::string serializeCrystalApplied(
    const CrystalAppliedView& applied);

}  // namespace api
