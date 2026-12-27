// uses-cert: stamp-file GOLD EF0F-2097-21A6-5E45
/// @file
/// The longest time of each kind of command.

#include "dsp/command_clock.hpp"

#include <algorithm>
#include <variant>

namespace dsp {

namespace {

/// The kind of each command of the mixer, the equalizer or an output. A new
/// one without a kind does not compile.
// uses-cert: stamp GOLD 6890-9D17-F8D1-41A2
struct MixKind {
    /// Strips are changed.
    // uses-cert: stamp GOLD EB3C-E935-BB61-ADB5
    CommandKind operator()(const mixer::EditScene& /*wanted*/) const
    {
        return CommandKind::Scene;
    }

    /// A scene is applied.
    // uses-cert: stamp GOLD 4A52-B6B0-6A28-BC5D
    CommandKind operator()(const mixer::RecallScene& /*wanted*/) const
    {
        return CommandKind::Scene;
    }

    /// A curve is played.
    // uses-cert: stamp GOLD 41AF-5033-5BA2-C2FB
    CommandKind operator()(const mixer::ShapeEq& /*wanted*/) const
    {
        return CommandKind::Curve;
    }

    /// The correction of an output is loaded.
    // uses-cert: stamp GOLD 0BB3-2B94-31D6-1E94
    CommandKind operator()(const mixer::LoadCorrection& /*wanted*/) const
    {
        return CommandKind::Correction;
    }
};

/// The kind of each change of the sound. No adapter sends one by itself. A
/// new one without a kind does not compile.
// uses-cert: stamp GOLD 637D-29A4-C16C-DA04
struct SoundKind {
    /// The loudness changes alone.
    // uses-cert: stamp GOLD 9628-E3F5-CD64-3D24
    CommandKind operator()(const SetLoudness& /*wanted*/) const
    {
        return CommandKind::Other;
    }

    /// The bass boost changes.
    // uses-cert: stamp GOLD 70E2-A867-A2AB-197D
    CommandKind operator()(const SetBassBoost& /*wanted*/) const
    {
        return CommandKind::Other;
    }

    /// The stereo spread changes.
    // uses-cert: stamp GOLD B3D2-FE11-FFE4-A233
    CommandKind operator()(const SetSpread& /*wanted*/) const
    {
        return CommandKind::Other;
    }

    /// The output matrix changes.
    // uses-cert: stamp GOLD F6A1-E476-0730-7426
    CommandKind operator()(const SetMatrix& /*wanted*/) const
    {
        return CommandKind::Other;
    }

    /// The compressor is loaded.
    // uses-cert: stamp GOLD BE55-C5F8-D3D1-0333
    CommandKind operator()(const LoadCompressor& /*wanted*/) const
    {
        return CommandKind::Other;
    }
};

/// The kind of each change of the paths. A new one without a kind does not
/// compile.
// uses-cert: stamp GOLD 6EC5-C09D-AA7F-705C
struct PathKind {
    /// The mixer mutes or opens the Bluetooth output.
    // uses-cert: stamp GOLD DE01-4F03-C25B-6E3F
    CommandKind operator()(const SetOutputMute& /*wanted*/) const
    {
        return CommandKind::Sound;
    }

    /// The mixer trims an input.
    // uses-cert: stamp GOLD F2CD-AAB1-275B-3C0F
    CommandKind operator()(const SetSourceTrim& /*wanted*/) const
    {
        return CommandKind::Sound;
    }

    /// No adapter ducks the programme.
    // uses-cert: stamp GOLD 82AA-64CE-29CB-81B6
    CommandKind operator()(const SetDucking& /*wanted*/) const
    {
        return CommandKind::Other;
    }

    /// No adapter selects a test signal.
    // uses-cert: stamp GOLD F35D-4E25-6F5E-F2C3
    CommandKind operator()(const SelectTestSignal& /*wanted*/) const
    {
        return CommandKind::Other;
    }

    /// An output is delayed.
    // uses-cert: stamp GOLD 71AB-7865-0866-9870
    CommandKind operator()(const SetToslinkDelay& /*wanted*/) const
    {
        return CommandKind::Sound;
    }
};

/// The kind of each command of the DSP task. A new one without a kind does
/// not compile.
// uses-cert: stamp GOLD DFD2-9C16-2011-C2B9
struct KindOf {
    /// The volume is ramped.
    // uses-cert: stamp GOLD 9FB7-3518-5FA7-C9D2
    CommandKind operator()(const SetVolumeDb& /*wanted*/) const
    {
        return CommandKind::Volume;
    }

    /// The source is muted.
    // uses-cert: stamp GOLD 4239-D006-C749-4684
    CommandKind operator()(const Mute& /*wanted*/) const
    {
        return CommandKind::Switch;
    }

    /// The source is let through.
    // uses-cert: stamp GOLD 7F7A-9B37-4D2B-712B
    CommandKind operator()(const Unmute& /*wanted*/) const
    {
        return CommandKind::Switch;
    }

    /// The inputs are crossed.
    // uses-cert: stamp GOLD D563-4B49-629C-D348
    CommandKind operator()(const SetSourceIndex& /*wanted*/) const
    {
        return CommandKind::Route;
    }

    /// Told apart one by one.
    // uses-cert: stamp GOLD 172C-22B9-CCB2-E90C
    CommandKind operator()(const SoundCommand& wanted) const
    {
        return std::visit(SoundKind{}, wanted);
    }

    /// Told apart one by one.
    // uses-cert: stamp GOLD F592-5AC5-481E-958E
    CommandKind operator()(const PathCommand& wanted) const
    {
        return std::visit(PathKind{}, wanted);
    }

    /// Bands change: the curve is loaded.
    // uses-cert: stamp GOLD 467F-4A64-84CE-C994
    CommandKind operator()(const ChangeFeature& /*wanted*/) const
    {
        return CommandKind::Curve;
    }

    /// The sound of a source is applied.
    // uses-cert: stamp GOLD 39EA-7408-5E2E-6392
    CommandKind operator()(const ApplySourceSound& /*wanted*/) const
    {
        return CommandKind::Profile;
    }

    /// Told apart one by one.
    // uses-cert: stamp GOLD 2C7C-4CA6-F86E-357E
    CommandKind operator()(const mixer::MixCommand& wanted) const
    {
        return std::visit(MixKind{}, wanted);
    }
};

}  // namespace

// uses-cert: stamp GOLD 2CC0-F573-16B3-0913
CommandKind kindOf(const AudioCommand& command) noexcept
{
    return std::visit(KindOf{}, command);
}

// uses-cert: stamp GOLD 2104-97AC-FBBB-6C64
void LongestCommands::keep(
    CommandKind kind, core::Delay<core::ms> took) noexcept
{
    auto& longest = longest_.at(std::to_underlying(kind));
    longest = std::max(longest, took.value());
}

// uses-cert: stamp GOLD 0286-135A-652C-59E6
core::Delay<core::ms> LongestCommands::of(CommandKind kind) const noexcept
{
    return core::Delay<core::ms>{longest_.at(std::to_underlying(kind))};
}

// uses-cert: stamp GOLD F326-8925-82EA-397E
BootInstant CommandClock::start() const
{
    return clock_.now();
}

// uses-cert: stamp GOLD 3B59-C1D9-55B4-08AD
void CommandClock::finish(CommandKind kind, BootInstant started)
{
    longest_.keep(kind,
        core::fromChrono<core::ms>(clock_.now().since(started)));
}

// uses-cert: stamp GOLD 60E5-5F8D-1421-3998
const LongestCommands& CommandClock::longest() const noexcept
{
    return longest_;
}

}  // namespace dsp
