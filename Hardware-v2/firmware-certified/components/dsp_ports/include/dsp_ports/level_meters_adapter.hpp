// uses-cert: stamp-file GOLD D02A-6D65-5D43-0421
/// @file
/// The meters of the HTTP layer over the last sweep of the DSP task.
#pragma once

#include <expected>

#include "api/level_meters.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/dsp_clock.hpp"
#include "dsp/meter_demand.hpp"
#include "dsp/meter_sweep.hpp"

namespace dsp_ports {

/// Answers from the published sweep and never touches the bus. Every call,
/// answered or not, notes the demand that makes the DSP task sweep: the
/// first call after a pause finds no recent sweep.
// uses-cert: stamp GOLD 3DA5-2876-1A39-CF61
class LevelMetersAdapter final : public api::ILevelMeters {
public:
    /// All three must outlive the adapter.
    // uses-cert: stamp GOLD 40EE-832C-870C-812F
    LevelMetersAdapter(const dsp::AudioSnapshot& snapshot,
                       dsp::MeterDemand& demand,
                       const dsp::IDspClock& clock) noexcept
        : snapshot_(snapshot), demand_(demand), clock_(clock) {}

    /// Inputs Radio and Bluetooth; the output is the one to Bluetooth.
    /// AnalogOff without the supply, Unavailable without a sweep younger
    /// than kMeterMaxAge.
    [[nodiscard]] std::expected<api::AudioLevelsView, api::PortFailure>
    levels() const override;

    /// Every meter and band; fails as levels() does.
    [[nodiscard]] std::expected<api::DspVuView, api::PortFailure> vu()
        const override;

private:
    [[nodiscard]] std::expected<dsp::MeterSweep, api::PortFailure> current()
        const;

    const dsp::AudioSnapshot& snapshot_;
    dsp::MeterDemand& demand_;
    const dsp::IDspClock& clock_;
};

}  // namespace dsp_ports
