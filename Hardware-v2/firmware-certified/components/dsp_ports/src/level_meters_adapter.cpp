// uses-cert: stamp-file GOLD CB6E-89C7-063E-4285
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
// uses-cert: stamp GOLD 3C21-1A96-635D-5FF4
api::FullScaleLevel fullScaleOf(core::Level<core::ddBFS> level)
{
    using Tenth = core::ddBFS::Scale;
    return {static_cast<double>(level.value()) * Tenth::num / Tenth::den};
}

/// The two channels of one meter of the sweep.
// uses-cert: stamp GOLD 3425-0DCF-08B3-A329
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
// uses-cert: stamp GOLD 22D8-B524-DC43-D31B
api::AudioLevelsView levelsViewOf(const dsp::MeterSweep& sweep)
{
    return {pairOf(sweep, kRadioMeter), pairOf(sweep, kBluetoothMeter),
            pairOf(sweep, kOutBluetoothMeter)};
}

/// Every meter and the bands, from the lowest.
// uses-cert: stamp GOLD 55DD-28DB-B061-88C1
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

}  // namespace

std::expected<api::AudioLevelsView, api::PortFailure>
// uses-cert: stamp GOLD 8B52-886A-78BE-35F2
LevelMetersAdapter::levels() const
{
    return current().transform(levelsViewOf);
}

// uses-cert: stamp GOLD 1173-F0CB-5E3D-19A7
std::expected<api::DspVuView, api::PortFailure> LevelMetersAdapter::vu()
    const
{
    return current().transform(vuViewOf);
}

/// Notes the demand, then gives the sweep if it may be shown.
// uses-cert: stamp GOLD A74F-77B9-63EA-FBCB
std::expected<dsp::MeterSweep, api::PortFailure> LevelMetersAdapter::current()
    const
{
    const dsp::BootInstant now = clock_.now();
    demand_.note(now);
    if (snapshot_.latest().state == dsp::DspState::AnalogOff) {
        return std::unexpected(api::PortFailure::AnalogOff);
    }
    const auto sweep = snapshot_.meters();
    if (!sweep || now.since(sweep->at) > kMeterMaxAge) {
        return std::unexpected(api::PortFailure::Unavailable);
    }
    return *sweep;
}

}  // namespace dsp_ports
