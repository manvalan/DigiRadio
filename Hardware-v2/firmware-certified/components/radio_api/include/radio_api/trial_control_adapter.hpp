// uses-cert: stamp-file GOLD D4C4-F9AC-3B14-20FE
/// @file
/// The trial port of the HTTP layer over the queue of the radio task.
#pragma once

#include "api/trial_control.hpp"
#include "core/monotonic_clock.hpp"
#include "radio/trial_overrides.hpp"
#include "radio_api/radio_command_queue.hpp"

namespace radio_api {

/// Implements api::ITrialControl with the property commands of the radio
/// task, each within the budget of a tune. It keeps a copy of the writes
/// the radio answered, for the state, which only the HTTP task reads.
// uses-cert: stamp GOLD BD4C-D94B-0A49-9E16
class TrialControlAdapter final : public api::ITrialControl {
public:
    /// The queue and the clock must outlive the adapter.
    TrialControlAdapter(IRadioCommandQueue& queue,
                        const core::IMonotonicClock& clock) noexcept;

    [[nodiscard]] std::expected<api::TrialProperty, api::TrialFault> read(
        std::uint16_t address) override;
    [[nodiscard]] std::expected<api::TrialWrite, api::TrialFault> write(
        api::TrialProperty property) override;
    [[nodiscard]] std::expected<std::int16_t, api::TrialFault>
    testRssi() override;
    [[nodiscard]] std::expected<void, api::TrialFault> factory() override;
    [[nodiscard]] api::PropertyTrialState state() const override;
    /// Refreshes the signal of the running band, then reads it.
    [[nodiscard]] std::expected<api::TrialSignal, api::TrialFault>
    signal() override;

private:
    /// Runs one command; how it went when it worked.
    [[nodiscard]] std::expected<radio::CommandStatus, api::TrialFault> run(
        const radio::RadioCommand& request);

    /// Writes an address the trial may write.
    [[nodiscard]] std::expected<api::TrialWrite, api::TrialFault> keep(
        radio::PropertyAddress address, radio::PropertyWord word);

    IRadioCommandQueue& queue_;
    const core::IMonotonicClock& clock_;
    radio::TrialOverrides copy_;
};

}  // namespace radio_api
