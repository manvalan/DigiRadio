// uses-cert: stamp-file GOLD 0BCB-30E7-0CF3-0D5E
/// @file
/// The radio behind the calibration port of the HTTP layer.
#pragma once

#include <expected>

#include "api/calibration_control.hpp"
#include "radio/calibration_command.hpp"
#include "radio/calibration_outcome.hpp"
#include "radio/time_seams.hpp"
#include "radio/wait_time.hpp"
#include "radio_api/radio_command_queue.hpp"

namespace radio_api {

/// Implements api::IRadioCalibration over the radio task: it answers
/// synchronously within the budget of the command. A command still queued at
/// its deadline is never carried out.
// uses-cert: stamp GOLD DFB8-C42D-D457-A354
class CalibrationControlAdapter final : public api::IRadioCalibration {
public:
    /// Both must outlive the adapter.
    CalibrationControlAdapter(IRadioCommandQueue& queue,
                              const radio::IClockMs& clock) noexcept;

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
    run(const radio::command::Calibration& request, radio::WaitMs budget);

    IRadioCommandQueue& queue_;
    const radio::IClockMs& clock_;
};

}  // namespace radio_api
