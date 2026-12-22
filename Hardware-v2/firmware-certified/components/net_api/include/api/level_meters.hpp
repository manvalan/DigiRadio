// uses-cert: stamp-file GOLD 5069-CB00-B057-425B
/// @file
/// Port to the cached measures of the DSP, given by its owner.
#pragma once

#include <array>
#include <expected>

#include "api/port_failure.hpp"
#include "api/sound_constants.hpp"

namespace api {

/// A digital level against full scale.
// uses-cert: stamp GOLD 17F1-1EEA-9559-5D37
struct FullScaleLevel {
    /// Value in dBFS.
    double db;
};

/// The two channels of one point of the signal path.
// uses-cert: stamp GOLD 73A5-1568-F45D-39E7
struct StereoLevel {
    /// Left channel.
    FullScaleLevel left{};
    /// Right channel.
    FullScaleLevel right{};
};

/// The levels the app shows.
// uses-cert: stamp GOLD D495-F12D-E857-9E15
struct AudioLevelsView {
    /// Input from the radio.
    StereoLevel radio{};
    /// Input from Bluetooth.
    StereoLevel bluetooth{};
    /// Output.
    StereoLevel output{};
};

/// The meters and the analyser of the DSP.
// uses-cert: stamp GOLD 093C-277A-368E-3869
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
// uses-cert: stamp GOLD FED7-13B1-BB82-AF45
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
