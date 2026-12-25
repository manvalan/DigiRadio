// uses-cert: stamp-file GOLD C9B7-BCD2-DE12-070B
/// @file
/// Switches the optical output on and off, mute and transmitter in order.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "dsp/dsp_error.hpp"
#include "dsp/output_power_port.hpp"
#include "dsp/output_strip_writer.hpp"
#include "dsp/toslink_register_port.hpp"

namespace dsp::mixer {

/// Why the transmitter is not touched. An ordered stop and the standby are
/// not here: the single gate of the writes towards the DSP refuses them.
enum class ToslinkRefusal : std::uint8_t {
    Download,
    OtaUpdate,
    AnalogOff,
    CoreNotRunning,
};

/// Asked before each command of the user.
// uses-cert: stamp GOLD 38D0-DE5F-776C-D842
class IToslinkConditions {
public:
    /// Lets the concrete conditions release their resources.
    virtual ~IToslinkConditions() = default;

    /// Why the transmitter may not be touched now; empty when it may.
    [[nodiscard]] virtual std::optional<ToslinkRefusal> refusal() const = 0;
};

/// What the optical output is known to be, for health.
enum class OpticalState : std::uint8_t {
    /// Not commanded yet, or the chip did not confirm.
    Unknown,
    Off,
    On,
};

/// What ToslinkPower uses. All must outlive it.
// uses-cert: stamp GOLD FD7A-8074-7D51-CBCC
struct ToslinkPorts {
    /// SPDIF_TX_EN.
    IToslinkEnableRegister& enable;
    /// When a command is refused.
    const IToslinkConditions& conditions;
    /// Writer of the mute of the output.
    OutputStripWriter& outputs;
};

/// The only writer of SPDIF_TX_EN. It closes the mute of the optical output
/// before it touches the transmitter and never opens it: level, routing and
/// the opening of the mute are the following steps of a scene. Not for use
/// from two tasks.
// uses-cert: stamp GOLD A26C-260B-1057-9B8F
class ToslinkPower final : public IOutputPowerSwitch {
public:
    /// Uses the ports.
    // uses-cert: stamp GOLD E35E-1FDC-C850-7003
    explicit ToslinkPower(ToslinkPorts ports) noexcept : ports_(ports) {}

    /// Only for the optical output; another one is BadArgument. A refusal
    /// touches nothing: Busy during a download or an update, NotPowered with
    /// the analog off, CoreNotRunning. Switching on an output already on
    /// writes nothing. A readback that disagrees twice is ReadbackMismatch:
    /// the state is Unknown and the mute stays closed.
    [[nodiscard]] std::expected<void, DspError> set(
        MixerOutput output, OutputPower power) override;

    /// Part of each download: mutes the output and writes the transmitter
    /// off, whatever it reads. An error leaves the optical output to be
    /// reported; the caller must not fail the start of the radio for it.
    [[nodiscard]] std::expected<void, DspError> afterDownload();

    /// What the output is known to be.
    // uses-cert: stamp GOLD 4881-80EA-24CA-6B8A
    [[nodiscard]] OpticalState state() const noexcept { return state_; }

private:
    std::expected<void, DspError> switchOn();
    std::expected<void, DspError> switchOff();
    std::expected<void, DspError> closeMute();
    void doubtUnlessRead(const std::expected<OutputPower, DspError>& read);
    std::expected<void, DspError> put(OutputPower wanted);

    ToslinkPorts ports_;
    OpticalState state_ = OpticalState::Unknown;
};

}  // namespace dsp::mixer
