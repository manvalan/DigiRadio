// uses-cert: stamp-file GOLD 38CF-92B9-727B-FE92
/// @file
/// The meters of the HTTP layer over the last sweep.

#include "dsp_ports/level_meters_adapter.hpp"

#include <cstddef>

#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

namespace {

static_assert(api::kVuBandCount == dsp::kBandCells.size(),
              "the app shows the bands of the program");

/// A level of the DSP in the dBFS of the app.
// uses-cert: stamp GOLD DEDE-F817-264E-FE51
api::FullScaleLevel fullScaleOf(core::Level<core::ddBFS> level)
{
    using Tenth = core::ddBFS::Scale;
    return {static_cast<double>(level.value()) * Tenth::num / Tenth::den};
}

/// The two channels of one meter of the sweep.
// uses-cert: stamp GOLD 724B-99E8-DE3E-E9CB
api::StereoLevel pairOf(const dsp::MeterSweep& sweep, dsp::StereoMeter meter)
{
    return {fullScaleOf(sweep.level(meter.left)),
            fullScaleOf(sweep.level(meter.right))};
}

constexpr dsp::StereoMeter kRadioMeter{
    dsp::MeterId::RadioLeft, dsp::MeterId::RadioRight};
constexpr dsp::StereoMeter kBluetoothMeter{
    dsp::MeterId::BluetoothLeft, dsp::MeterId::BluetoothRight};
constexpr dsp::StereoMeter kEsp32Meter{
    dsp::MeterId::Esp32Left, dsp::MeterId::Esp32Right};
constexpr dsp::StereoMeter kOutBluetoothMeter{
    dsp::MeterId::OutBluetoothLeft, dsp::MeterId::OutBluetoothRight};
constexpr dsp::StereoMeter kOutLineMeter{
    dsp::MeterId::OutLineLeft, dsp::MeterId::OutLineRight};

/// The levels of the app. Its one output is the one to Bluetooth, as the
/// legacy firmware had it.
// uses-cert: stamp GOLD 8E98-3D36-DBFC-63D3
api::AudioLevelsView levelsViewOf(const dsp::MeterSweep& sweep)
{
    return {pairOf(sweep, kRadioMeter), pairOf(sweep, kBluetoothMeter),
            pairOf(sweep, kOutBluetoothMeter)};
}

/// Every meter and the bands, from the lowest.
// uses-cert: stamp GOLD C208-EB44-64AB-F06B
api::DspVuView vuViewOf(const dsp::MeterSweep& sweep)
{
    api::DspVuView view{pairOf(sweep, kRadioMeter),
        pairOf(sweep, kBluetoothMeter), pairOf(sweep, kEsp32Meter),
        pairOf(sweep, kOutBluetoothMeter), pairOf(sweep, kOutLineMeter)};
    for (std::size_t band = 0; band < view.bands.size(); ++band) {
        view.bands[band] = fullScaleOf(sweep.bands[band]);
    }
    return view;
}

/// Why there is no sweep to show: a running program whose audio was read is
/// only warming up.
// uses-cert: stamp GOLD 1A32-9DF0-EDEA-D10B
api::PortFailure missingIn(const dsp::DspSnapshot& status)
{
    return status.state == dsp::DspState::Running && status.audio
               ? api::PortFailure::Warming
               : api::PortFailure::Unavailable;
}

}  // namespace

std::expected<api::AudioLevelsView, api::PortFailure>
// uses-cert: stamp GOLD EEF5-BEFD-B062-023F
LevelMetersAdapter::levels() const
{
    return current().transform(levelsViewOf);
}

// uses-cert: stamp GOLD 4226-1D03-B43D-DD7E
std::expected<api::DspVuView, api::PortFailure> LevelMetersAdapter::vu()
    const
{
    return current().transform(vuViewOf);
}

/// Notes the demand, then gives the sweep if it may be shown.
// uses-cert: stamp GOLD 2DC4-6668-2832-13A3
std::expected<dsp::MeterSweep, api::PortFailure> LevelMetersAdapter::current()
    const
{
    const dsp::BootInstant now = clock_.now();
    demand_.note(now);
    const dsp::DspSnapshot status = snapshot_.latest();
    if (status.state == dsp::DspState::AnalogOff) {
        return std::unexpected(api::PortFailure::AnalogOff);
    }
    const auto sweep = snapshot_.meters();
    if (!sweep || now.since(sweep->at) > kMeterMaxAge) {
        return std::unexpected(missingIn(status));
    }
    return *sweep;
}

}  // namespace dsp_ports
