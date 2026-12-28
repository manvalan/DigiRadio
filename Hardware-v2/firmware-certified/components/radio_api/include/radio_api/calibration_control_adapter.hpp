// uses-cert: stamp-file GOLD 8A2D-4731-B842-4E11
/// @file
/// The radio behind the calibration port of the HTTP layer.
#pragma once

#include <expected>

#include "api/radio_calibration.hpp"
#include "radio/analog_state.hpp"
#include "radio/antenna_store.hpp"
#include "radio/calibration_command.hpp"
#include "radio/calibration_outcome.hpp"
#include "core/monotonic_clock.hpp"
#include "radio_api/crystal_proposal_memory.hpp"
#include "radio_api/radio_command_queue.hpp"

namespace radio_api {

/// What the calibration port is built over. All must outlive it.
// uses-cert: stamp GOLD AD5A-6D1E-3243-A36C
struct CalibrationAdapterPorts {
    /// The way to the radio task.
    IRadioCommandQueue& queue;
    /// The clock the budgets are told on.
    const core::IMonotonicClock& clock;
    /// Whether the analog side is on, and its power-ons.
    const radio::IAnalogState& analog;
    /// The default antenna capacitor of each band.
    radio::IAntennaCapStore& antennas;
};

/// Implements api::IRadioCalibration over the radio task: it answers
/// synchronously within the budget of the command. A command still queued at
/// its deadline is never carried out. It remembers what the last measure
/// proposed: a failed measure, a new power-on of the analog side or a stored
/// application forget it.
// uses-cert: stamp GOLD DCE1-6C80-FB8D-19C4
class CalibrationControlAdapter final : public api::IRadioCalibration {
public:
    /// Over the ports.
    explicit CalibrationControlAdapter(
        const CalibrationAdapterPorts& ports) noexcept;

    /// See the interface.
    [[nodiscard]] std::expected<void, api::PortFailure> saveAntennaCap(
        const api::AntennaCalibration& calibration) override;

    /// See the interface.
    [[nodiscard]] std::expected<api::CrystalProposalView,
                                api::CalibrationFailure>
    measureCrystal(const api::CrystalMeasureRequest& request,
                   core::Delay<core::ms> within) override;

    /// See the interface.
    [[nodiscard]] std::expected<api::CrystalAppliedView,
                                api::CalibrationFailure>
    applyCrystal(const api::CrystalChange& change,
                 core::Delay<core::ms> within) override;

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

    CalibrationAdapterPorts ports_;
    CrystalProposalMemory memory_;
};

}  // namespace radio_api
