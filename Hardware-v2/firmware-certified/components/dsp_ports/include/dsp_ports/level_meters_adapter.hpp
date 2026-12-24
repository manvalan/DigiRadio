// uses-cert: stamp-file GOLD 852A-FB70-6F9B-886E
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
// uses-cert: stamp GOLD 405D-5BF2-B6C7-5EF6
class LevelMetersAdapter final : public api::ILevelMeters {
public:
    /// All three must outlive the adapter.
    // uses-cert: stamp GOLD AFBC-85D5-E88D-1506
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
