// uses-cert: stamp-file GOLD 3C17-D77F-3F75-2BF7
/// @file
/// The radio behind the calibration port of the HTTP layer.
#pragma once

#include <expected>

#include "api/calibration_control.hpp"
#include "radio/analog_state.hpp"
#include "radio/calibration_command.hpp"
#include "radio/calibration_outcome.hpp"
#include "core/monotonic_clock.hpp"
#include "radio_api/crystal_proposal_memory.hpp"
#include "radio_api/radio_command_queue.hpp"

namespace radio_api {

/// Implements api::IRadioCalibration over the radio task: it answers
/// synchronously within the budget of the command. A command still queued at
/// its deadline is never carried out. It remembers what the last measure
/// proposed: a failed measure, a new power-on of the analog side or a stored
/// application forget it.
// uses-cert: stamp GOLD F1E1-D3B2-9B56-C8F6
class CalibrationControlAdapter final : public api::IRadioCalibration {
public:
    /// All must outlive the adapter.
    CalibrationControlAdapter(IRadioCommandQueue& queue,
                              const core::IMonotonicClock& clock,
                              const radio::IAnalogState& analog) noexcept;

    /// See the interface.
    [[nodiscard]] std::expected<api::CrystalProposalView,
                                api::CalibrationFailure>
    measureCrystal(const api::CrystalMeasureRequest& request) override;

    /// See the interface.
    [[nodiscard]] std::expected<api::CrystalAppliedView,
                                api::CalibrationFailure>
    applyCrystal(const api::CrystalChange& change) override;

private:
    /// The command, unless the analog side is off or it asks for values the
    /// last measure did not propose.
    [[nodiscard]] std::expected<radio::command::ApplyCrystal,
                                api::CalibrationFailure>
    confirmed(const radio::command::ApplyCrystal& command) const;

    /// Submits a calibration within the budget and unwraps its answer.
    [[nodiscard]] std::expected<radio::CalibrationOutcome::value_type,
                                api::CalibrationFailure>
    run(const radio::command::Calibration& request,
        core::Delay<core::ms> budget);

    IRadioCommandQueue& queue_;
    const core::IMonotonicClock& clock_;
    const radio::IAnalogState& analog_;
    CrystalProposalMemory memory_;
};

}  // namespace radio_api
