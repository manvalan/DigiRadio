// uses-cert: stamp-file GOLD 5121-394F-E3A4-2F91
/// @file
/// How long the longest command of each kind took the DSP task.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "core/quantity.hpp"
#include "core/units.hpp"
#include "dsp/audio_command.hpp"
#include "dsp/boot_instant.hpp"
#include "dsp/dsp_clock.hpp"

namespace dsp {

/// The commands told apart by the time their caller allows them, each named
/// after that wait. Other has the commands no adapter sends; it stays last.
enum class CommandKind : std::uint8_t {
    Curve,
    Scene,
    Route,
    Volume,
    Correction,
    Switch,
    Sound,
    Profile,
    Other
};

/// How many kinds there are.
constexpr std::size_t kCommandKinds =
    std::size_t{std::to_underlying(CommandKind::Other)} + 1;

/// The kind of a command.
[[nodiscard]] CommandKind kindOf(const AudioCommand& command) noexcept;

/// The longest time seen for each kind of command. It only grows; every kind
/// starts at zero.
// uses-cert: stamp GOLD 3A67-D2C6-E210-0445
class LongestCommands {
public:
    /// Takes the time one command of the kind took.
    void keep(CommandKind kind, core::Delay<core::ms> took) noexcept;

    /// The longest time taken of the kind.
    [[nodiscard]] core::Delay<core::ms> of(CommandKind kind) const noexcept;

private:
    /// In the order of CommandKind.
    std::array<core::ms::Rep, kCommandKinds> longest_{};
};

/// Times the commands the DSP task carries out. It only reads the clock: it
/// never touches the bus.
// uses-cert: stamp GOLD B81E-6A88-DFBC-932A
class CommandClock {
public:
    /// The clock must outlive the object.
    // uses-cert: stamp GOLD B854-5FBD-A6CB-C901
    explicit CommandClock(const IDspClock& clock) noexcept : clock_(clock) {}

    /// The instant a command begins.
    [[nodiscard]] BootInstant start() const;

    /// Keeps the time passed since a command of this kind began.
    void finish(CommandKind kind, BootInstant started);

    /// The longest times so far.
    [[nodiscard]] const LongestCommands& longest() const noexcept;

private:
    const IDspClock& clock_;
    LongestCommands longest_{};
};

}  // namespace dsp
