// uses-cert: stamp-file GOLD 7BD8-FD5F-3567-23FB
/// @file
/// What a test of the audio lines asks of the DSP, from outside its task.
#pragma once

#include <cstdint>
#include <expected>

#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include "dsp/meter_probe.hpp"
#include "dsp/sound_modes.hpp"
#include "dsp/spdif_probe.hpp"

namespace dsp {

/// Why a measure or a command of the probe failed.
enum class ProbeError : std::uint8_t { Busy, Timeout, Dsp };

/// Why the chip cannot be probed now.
enum class DspBlocked : std::uint8_t {
    /// Its program is being downloaded, or it is lent to another one.
    Loading,
    /// Not running, or what it holds is not known.
    Unavailable,
};

/// What a test changes on the DSP and must put back.
// uses-cert: stamp GOLD C3F0-448F-D159-D9DE
struct DspRestorePoint {
    /// Master volume.
    core::VolumeLevel volume;
    /// Bluetooth output.
    MuteState output;
    /// What the outputs play.
    TestSignal signal;
};

/// Port to the meters and the test signals of the running program. No
/// method may be called from the DSP task.
// uses-cert: stamp GOLD 9CE4-1EE4-9303-57EC
class IDspLineProbe {
public:
    /// Lets the concrete probe release its resources.
    virtual ~IDspLineProbe() = default;

    /// What to put back after a test; a query only.
    [[nodiscard]] virtual std::expected<DspRestorePoint, DspBlocked>
    restorePoint() const = 0;

    /// Whether the program runs and its audio is known, at any volume; a
    /// query only.
    [[nodiscard]] virtual std::expected<void, DspBlocked>
    programReady() const = 0;

    /// Leaves a measure for the DSP task and returns at once. Each armed
    /// measure must be collected before the next one.
    [[nodiscard]] virtual std::expected<ProbeSlot::Ticket, ProbeError> arm(
        const ProbeRequest& asked) = 0;

    /// Waits for an armed measure.
    [[nodiscard]] virtual std::expected<StereoLevel, ProbeError> collect(
        ProbeSlot::Ticket ticket, core::Delay<core::ms> timeout) = 0;

    /// Asks the DSP task for the state of the S/PDIF transmitter.
    [[nodiscard]] virtual std::expected<SpdifState, ProbeError> checkSpdif(
        core::Delay<core::ms> timeout) = 0;

    /// Plays the programme or a test signal.
    [[nodiscard]] virtual std::expected<void, ProbeError> setTestSignal(
        TestSignal signal) = 0;

    /// Mutes or lets through the Bluetooth output.
    [[nodiscard]] virtual std::expected<void, ProbeError> setOutputMute(
        MuteState state) = 0;

    /// Has the DSP task download the program again. It returns once the
    /// reload is under way: programReady() succeeds when it is back.
    [[nodiscard]] virtual std::expected<void, ProbeError>
    reloadProgram() = 0;
};

}  // namespace dsp
