// uses-cert: stamp-file GOLD 3A65-78B0-9601-C88B
/// @file
/// Everything the audio test asks of the rest of the radio.
#pragma once

#include "aio/i2s_probe.hpp"
#include "bt1058/a2dp_probe.hpp"
#include "core/monotonic_clock.hpp"
#include "dsp/bridge_ports.hpp"
#include "dsp/esp_i2s_option.hpp"
#include "dsp/line_probe.hpp"
#include "dsp/u14_ports.hpp"
#include "radio_api/radio_test_source.hpp"
#include "svc/source_ports.hpp"
#include "svc/volume_port.hpp"

namespace atest {

/// Whether the radio is about to restart.
// uses-cert: stamp GOLD C1D0-B5F7-B909-410A
class IRestartWatch {
public:
    /// Lets the concrete watch release its resources.
    virtual ~IRestartWatch() = default;

    /// True from the request of a restart until it happens. A query only.
    [[nodiscard]] virtual bool restartScheduled() const = 0;
};

/// Whether something is moving the volume on its own.
// uses-cert: stamp GOLD 5DCE-F8FE-1191-0EA9
class IFadeActivity {
public:
    /// Lets the concrete source release its resources.
    virtual ~IFadeActivity() = default;

    /// True while an alarm or the sleep timer fades. A query only.
    [[nodiscard]] virtual bool fading() const = 0;
};

/// What the test measures and waits with.
// uses-cert: stamp GOLD 192F-08A2-AC3B-ED3C
struct Bench {
    /// Meters, test signals and output mute.
    dsp::IDspLineProbe& dsp;
    /// The same path as the volume command.
    svc::IVolume& volume;
    /// Lets time pass.
    svc::IWait& wait;
    /// Time since boot.
    const core::IMonotonicClock& clock;
};

/// What gives the signals and hears them.
// uses-cert: stamp GOLD 6646-B393-30DC-CE35
struct Sources {
    /// Test tone of the tuner.
    radio_api::IRadioTestSource& radio;
    /// A2DP state.
    bt1058::IA2dpProbe& a2dp;
    /// ESP32 side of the I2S.
    aio::II2sProbe& i2s;
    /// Whether that side is in use.
    const dsp::IEspI2sOption& espI2s;
};

/// What must be quiet for the test to start.
// uses-cert: stamp GOLD C889-59C9-AC55-C0B2
struct Conditions {
    /// Analog supply and its power-up.
    const svc::IAnalogStatus& analog;
    /// Firmware update.
    const dsp::IUpdateActivity& update;
    /// Restart.
    const IRestartWatch& restart;
    /// Alarm and sleep fades.
    const IFadeActivity& fade;
    /// SigmaStudio+ bridge.
    const dsp::IBridgeActivity& bridge;
};

/// All the ports; everything must outlive the test.
// uses-cert: stamp GOLD E48B-C878-8248-2A79
struct AudioTestPorts {
    /// Measure and time.
    Bench bench;
    /// Signals.
    Sources sources;
    /// Admission.
    Conditions conditions;
};

}  // namespace atest
