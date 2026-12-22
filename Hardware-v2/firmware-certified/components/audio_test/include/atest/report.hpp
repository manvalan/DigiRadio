// uses-cert: stamp-file GOLD 44FC-CB7E-38B2-B62B
/// @file
/// What the audio test says of each line and of the whole.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <variant>

#include "atest/audio_test_constants.hpp"
#include "core/point.hpp"
#include "core/quantity.hpp"
#include "dsp/meter_types.hpp"

namespace atest {

/// The digital audio lines, in the order they are tested.
enum class AudioLine : std::uint8_t {
    RadioToDsp,
    DspToBt,
    DspToEsp32,
    Esp32ToDsp,
    Toslink,
};

/// Why a line failed.
enum class FailReason : std::uint8_t {
    BelowThreshold,
    NoContrast,
    NotStreaming,
    I2sSilent,
    SourceError,
    DspError,
    RegisterMismatch,
};

/// Why a line was not tried.
enum class NotRunReason : std::uint8_t {
    /// The test did not get to it.
    NotStarted,
    AnalogOff,
    I2sOptionOff,
    NoSpeaker,
    ModuleNotReady,
    /// The module gave no reading in time.
    NoFreshReading,
    DspNotRunning,
    PowerLost,
    Busy,
    /// The time of the whole test ran out.
    Deadline,
};

/// The levels with the source on and, where it can be done, silenced.
// uses-cert: stamp GOLD 7474-1CE7-B191-735D
struct Contrast {
    /// Source on.
    dsp::StereoLevel on;
    /// Source silenced.
    std::optional<dsp::StereoLevel> muted{};

    /// Same levels.
    bool operator==(const Contrast&) const = default;
};

/// The line works; a line judged from registers has no levels.
// uses-cert: stamp GOLD 0198-1D0C-6B15-C24C
struct LinePass {
    /// What was measured.
    std::optional<Contrast> seen{};
};

/// The line does not work.
// uses-cert: stamp GOLD 6E15-93C8-0506-415F
struct LineFail {
    /// Cause.
    FailReason why;
    /// What was measured, if anything.
    std::optional<Contrast> seen{};
};

/// The line was not tried. It never counts as passed.
// uses-cert: stamp GOLD 0F53-2A66-98BD-D0D9
struct LineNotRun {
    /// Cause.
    NotRunReason why = NotRunReason::NotStarted;
};

/// Result of one line.
using LineResult = std::variant<LinePass, LineFail, LineNotRun>;

/// Result of the whole test.
enum class Overall : std::uint8_t { Pass, PassWithNotRun, Fail, Aborted };

/// Whether what the test changed was put back.
enum class Restore : std::uint8_t {
    Done,
    /// Something is not as it was.
    Failed,
    /// A DSP fault: the test signal could not be put back, not even by
    /// downloading the program again, and the speaker is left muted. It is
    /// not the mute of the user.
    MutedWithFault,
};

/// Why the test was not admitted: nothing was touched.
enum class Refusal : std::uint8_t {
    AnalogOff,
    Updating,
    RestartScheduled,
    Fading,
    BridgeOpen,
    DspLoading,
    DspUnavailable,
};

/// The whole report.
// uses-cert: stamp GOLD 7500-10FE-7DB7-7A7A
struct AudioTestReport {
    /// One result for each AudioLine; NotStarted until tried.
    std::array<LineResult, kAudioLineCount> lines{LineNotRun{},
        LineNotRun{}, LineNotRun{}, LineNotRun{}, LineNotRun{}};
    /// The verdict.
    Overall overall = Overall::Aborted;
    /// Set when the test was refused.
    std::optional<Refusal> refused{};
    /// Volume, output mute and test signal.
    Restore restore = Restore::Done;
    /// When the test began.
    core::Instant<core::ms> started{core::Delay<core::ms>{0}};
    /// When it ended.
    core::Instant<core::ms> finished{core::Delay<core::ms>{0}};
};

}  // namespace atest
