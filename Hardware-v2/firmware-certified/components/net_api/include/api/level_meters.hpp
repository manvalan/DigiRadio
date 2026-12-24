// uses-cert: stamp-file GOLD 404A-054B-FBEB-84D3
/// @file
/// Port to the cached measures of the DSP, given by its owner.
#pragma once

#include <array>
#include <expected>

#include "api/port_failure.hpp"
#include "api/sound_constants.hpp"

namespace api {

/// A digital level against full scale.
// uses-cert: stamp GOLD 5F86-55D3-0309-BA1C
struct FullScaleLevel {
    /// Value in dBFS.
    double db;
};

/// The two channels of one point of the signal path.
// uses-cert: stamp GOLD 07AA-1762-3675-50CD
struct StereoLevel {
    /// Left channel.
    FullScaleLevel left{};
    /// Right channel.
    FullScaleLevel right{};
};

/// The levels the app shows.
// uses-cert: stamp GOLD 54E1-0F9B-7450-B283
struct AudioLevelsView {
    /// Input from the radio.
    StereoLevel radio{};
    /// Input from Bluetooth.
    StereoLevel bluetooth{};
    /// Output.
    StereoLevel output{};
};

/// The meters and the analyser of the DSP.
// uses-cert: stamp GOLD 1A29-3DA9-9156-FD43
struct DspVuView {
    /// Input from the radio.
    StereoLevel radio{};
    /// Input from Bluetooth.
    StereoLevel bluetooth{};
    /// Input from the ESP32.
    StereoLevel esp32{};
    /// Output to Bluetooth.
    StereoLevel outBluetooth{};
    /// Line output.
    StereoLevel outLine{};
    /// Analyser bands, from the lowest.
    std::array<FullScaleLevel, kVuBandCount> bands{};
};

/// Reads the measures the DSP task last published. The calls change
/// nothing, take no bus transfer and answer at once. With the analog
/// section off they answer AnalogOff.
// uses-cert: stamp GOLD 17E6-ECDF-3F06-026D
class ILevelMeters {
public:
    /// Lets the concrete port release its resources.
    virtual ~ILevelMeters() = default;

    /// The last levels.
    [[nodiscard]] virtual std::expected<AudioLevelsView, PortFailure>
    levels() const = 0;

    /// The last meters and bands.
    [[nodiscard]] virtual std::expected<DspVuView, PortFailure> vu()
        const = 0;
};

}  // namespace api
