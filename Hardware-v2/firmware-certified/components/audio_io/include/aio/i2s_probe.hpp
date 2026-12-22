// uses-cert: stamp-file GOLD A133-1676-18A0-73CC
/// @file
/// The share of the audio test that runs on the ESP32 side of the I2S. Port
/// as proposed in the element file of the ESP32 I2S (E1).
#pragma once

#include <cstdint>
#include <optional>
#include <variant>

#include "aio/i2s_probe_constants.hpp"
#include "aio/pcm_frame.hpp"
#include "core/bounded.hpp"
#include "core/quantity.hpp"

namespace aio {

/// Frequency of a probe tone.
using ProbeFrequency =
    core::Bounded<core::Frequency<core::Hz>, ProbeFrequencyRange>;

/// Peak sent, or the least peak expected.
using ProbeLevel = core::Bounded<core::Level<core::ddBFS>, ProbeLevelRange>;

/// How long a tone is sent.
using ProbeDuration =
    core::Bounded<core::Delay<core::ms>, ProbeDurationRange>;

/// Channels that carry the tone.
enum class ProbeChannels : std::uint8_t { Both, Left, Right };

/// Tone to send.
// uses-cert: stamp GOLD 9222-B6A9-2359-6ACE
struct ProbeTone {
    /// Its frequency.
    ProbeFrequency frequency;
    /// Its peak.
    ProbeLevel peak;
    /// Where it goes.
    ProbeChannels channels;
};

/// What a listen expects.
// uses-cert: stamp GOLD 2FB8-5F86-339D-8C6D
struct ToneExpectation {
    /// Frequency.
    ProbeFrequency frequency;
    /// Least level.
    ProbeLevel minimum;
};

/// Measured level of both channels.
// uses-cert: stamp GOLD 6FC2-F2C4-B19A-78E7
struct ToneLevels {
    /// Left channel.
    core::Level<core::ddBFS> left;
    /// Right channel.
    core::Level<core::ddBFS> right;
};

/// What a listen measured.
// uses-cert: stamp GOLD B8D4-929B-6BB2-A92E
struct ToneReading {
    /// Whole signal.
    ToneLevels rms;
    /// Peak at the expected frequency.
    ToneLevels tone;
};

/// Why the probe failed.
enum class I2sProbeFailure : std::uint8_t {
    OpenFailed,
    NoClock,
    IoFailed,
    Silent,
    OneChannelSilent,
    WrongFrequency,
};

/// Why it was not tried.
enum class I2sProbeSkip : std::uint8_t { OptionOff, DspNotRunning, Busy };

/// The tone was there.
// uses-cert: stamp GOLD A86F-62F3-0EED-491B
struct ProbePass {};

/// The probe failed.
// uses-cert: stamp GOLD 1BCC-0113-68E5-D6CF
struct ProbeFail {
    /// Cause.
    I2sProbeFailure why;
};

/// The probe cannot be tried.
// uses-cert: stamp GOLD 0002-F075-1D5F-D86E
struct ProbeNotRun {
    /// Cause.
    I2sProbeSkip why;
};

/// Outcome of a listen.
using ListenOutcome = std::variant<ProbePass, ProbeFail, ProbeNotRun>;

/// Outcome and measure of a listen.
// uses-cert: stamp GOLD 7DC8-5629-4701-F73B
struct ListenReport {
    /// Verdict.
    ListenOutcome outcome;
    /// Measure, when one was taken.
    std::optional<ToneReading> reading;
};

/// The tone was sent.
// uses-cert: stamp GOLD 918E-F551-8F71-D987
struct Played {
    /// Frames sent.
    FrameCount sent;
};

/// Outcome of a play.
using PlayOutcome = std::variant<Played, ProbeFail, ProbeNotRun>;

/// The ESP32 side of the audio test. Both calls block for a bounded time;
/// one caller at a time.
// uses-cert: stamp GOLD CD83-8857-3405-50FD
class II2sProbe {
public:
    /// Lets the concrete probe release its resources.
    virtual ~II2sProbe() = default;

    /// Listens for the tone on the data from the DSP.
    [[nodiscard]] virtual ListenReport listen(
        const ToneExpectation& expected) = 0;

    /// Sends the tone to the DSP for this long.
    [[nodiscard]] virtual PlayOutcome play(
        const ProbeTone& tone, ProbeDuration duration) = 0;
};

}  // namespace aio
