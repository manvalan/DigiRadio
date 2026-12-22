// uses-cert: stamp-file GOLD F08B-C502-624C-34A2
/// @file
/// The radio behind the calibration port of the HTTP layer.
#pragma once

#include <expected>

#include "api/calibration_control.hpp"
#include "radio/calibration_command.hpp"
#include "radio/calibration_outcome.hpp"
#include "core/monotonic_clock.hpp"
#include "radio_api/radio_command_queue.hpp"

namespace radio_api {

/// Implements api::IRadioCalibration over the radio task: it answers
/// synchronously within the budget of the command. A command still queued at
/// its deadline is never carried out.
// uses-cert: stamp GOLD 1D72-9FFA-F9C6-F915
class CalibrationControlAdapter final : public api::IRadioCalibration {
public:
    /// Both must outlive the adapter.
    CalibrationControlAdapter(IRadioCommandQueue& queue,
                              const core::IMonotonicClock& clock) noexcept;

    /// See the interface.
    [[nodiscard]] std::expected<api::CrystalProposalView,
                                api::CalibrationFailure>
    measureCrystal(const api::CrystalMeasureRequest& request) override;

    /// See the interface.
    [[nodiscard]] std::expected<api::CrystalAppliedView,
                                api::CalibrationFailure>
    applyCrystal(const api::CrystalChange& change) override;

private:
    /// Submits a calibration within the budget and unwraps its answer.
    [[nodiscard]] std::expected<radio::CalibrationOutcome::value_type,
                                api::CalibrationFailure>
    run(const radio::command::Calibration& request,
        core::Delay<core::ms> budget);

    IRadioCommandQueue& queue_;
    const core::IMonotonicClock& clock_;
};

}  // namespace radio_api
