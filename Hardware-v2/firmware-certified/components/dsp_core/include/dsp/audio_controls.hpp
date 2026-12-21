// uses-cert: stamp-file GOLD 3F85-14BC-5DAF-B86E
/// @file
/// Volume, mute and source commands of the DSP program.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/run_state.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/volume_ramp.hpp"

namespace dsp {

/// Inputs of the source selector, in the order of its index.
enum class SourceIndex : std::uint8_t { Radio, Bluetooth, Beep, Esp32 };

/// The ports of the audio controls. All of them must outlive the object that
/// uses them.
// uses-cert: stamp GOLD DA96-A79E-3E9E-F0D4
struct AudioPorts {
    /// Slave port of the chip.
    IAdauBus& bus;
    /// Waits for transfers and ramps.
    IDspDelay& delay;
    /// Run state of the core, only asked.
    const IDspRunState& runState;
};

/// Commands on the running program. Every command first asks whether the
/// core runs; if not, it gives CoreNotRunning and writes nothing. Only
/// setVolume can make the output louder than the user left it.
// uses-cert: stamp GOLD 417C-01B8-3699-7636
class AudioControls {
public:
    /// Assumes a freshly downloaded program is not muted; the volume is
    /// never assumed, each ramp reads it from the chip.
    // uses-cert: stamp GOLD A3D7-36E3-425A-B4E5
    explicit AudioControls(AudioPorts ports) noexcept
        : runState_(ports.runState),
          bus_(ports.bus),
          delay_(ports.delay),
          writer_(ports.bus, ports.delay),
          ramp_(writer_, ports.delay) {}

    /// Reads the volume the chip holds and ramps from there; see
    /// readMasterVolume and VolumeRamp::rampTo. A failed or implausible read
    /// is returned and nothing is written.
    std::expected<void, DspError> setVolume(double db);

    /// Mutes the source. The mute stays until unmute().
    std::expected<void, DspError> mute();

    /// Lets the source through again.
    std::expected<void, DspError> unmute();

    /// Mutes, switches the selector and unmutes, without a click. A mute
    /// asked with mute() is kept. After a bus error the source stays muted.
    std::expected<void, DspError> selectSource(SourceIndex source);

    /// Volume of the last ramp; see VolumeRamp::volumeDb.
    // uses-cert: stamp GOLD 9B07-275E-3D0C-B753
    [[nodiscard]] double volumeDb() const noexcept { return ramp_.volumeDb(); }

private:
    [[nodiscard]] std::expected<void, DspError> requireRunning() const;
    std::expected<void, DspError> switchMuted(SourceIndex source);

    const IDspRunState& runState_;
    IAdauBus& bus_;
    IDspDelay& delay_;
    SafeloadWriter writer_;
    VolumeRamp ramp_;
    bool muted_ = false;
};

}  // namespace dsp
