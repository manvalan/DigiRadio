// uses-cert: stamp-file GOLD BB51-3D0E-0720-849E
/// @file
/// Port through which the HTTP layer calibrates the crystal.
#pragma once

#include <cstdint>
#include <expected>

#include "api/calibration_views.hpp"

namespace api {

/// Why a calibration did not go through, with its HTTP status.
enum class CalibrationFailure : std::uint8_t {
    /// 503 analog_off.
    AnalogOff,
    /// 409 listening.
    Listening,
    /// 422 weak_signal.
    WeakSignal,
    /// 422 unstable.
    Unstable,
    /// 422 stations_disagree.
    StationsDisagree,
    /// 422 out_of_limits.
    OutOfLimits,
    /// 422 tune_failed.
    TuneFailed,
    /// 500 boot_failed.
    BootFailed,
    /// 400 invalid_json: a value outside what the radio accepts.
    Rejected,
    /// No answer within the limit of the route.
    Timeout,
    /// The radio could not serve the request.
    Unavailable,
    /// 409 not_measured: the values are not those of the last measure.
    NotMeasured,
};

/// The calibration commands. Both are explicit and answer synchronously:
/// measure within 30 s, apply within 10 s. A GET never calibrates.
// uses-cert: stamp GOLD 8E8B-097D-ACB9-D522
class IRadioCalibration {
public:
    /// Lets the concrete port release its resources.
    virtual ~IRadioCalibration() = default;

    /// Measures and proposes; stores nothing.
    [[nodiscard]] virtual std::expected<CrystalProposalView,
                                        CalibrationFailure>
    measureCrystal(const CrystalMeasureRequest& request) = 0;

    /// Boots with the values and stores them, only when they are those the
    /// last measure proposed.
    [[nodiscard]] virtual std::expected<CrystalAppliedView,
                                        CalibrationFailure>
    applyCrystal(const CrystalChange& change) = 0;
};

}  // namespace api
