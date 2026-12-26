// uses-cert: stamp-file GOLD 9F49-EC93-3F88-B88F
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

/// The kind of each command of the DSP task. A new one without a kind does
/// not compile.
// uses-cert: stamp GOLD 7D7A-775D-19F5-1BC0
struct KindOf {
    /// The volume is ramped.
    // uses-cert: stamp GOLD 9FB7-3518-5FA7-C9D2
    CommandKind operator()(const SetVolumeDb& /*wanted*/) const
    {
        return CommandKind::Volume;
    }

    /// The source is muted.
    // uses-cert: stamp GOLD 2E63-216D-CE82-1D46
    CommandKind operator()(const Mute& /*wanted*/) const
    {
        return CommandKind::Other;
    }

    /// The source is let through.
    // uses-cert: stamp GOLD 99E3-B485-1F0F-B85A
    CommandKind operator()(const Unmute& /*wanted*/) const
    {
        return CommandKind::Other;
    }

    /// The inputs are crossed.
    // uses-cert: stamp GOLD D563-4B49-629C-D348
    CommandKind operator()(const SetSourceIndex& /*wanted*/) const
    {
        return CommandKind::Route;
    }

    /// An enhancement or the dynamics change.
    // uses-cert: stamp GOLD 08B3-F2F3-D3F0-4141
    CommandKind operator()(const SoundCommand& /*wanted*/) const
    {
        return CommandKind::Other;
    }

    /// A path or an output changes.
    // uses-cert: stamp GOLD 8D59-347F-925B-E9CD
    CommandKind operator()(const PathCommand& /*wanted*/) const
    {
        return CommandKind::Other;
    }

    /// Bands change: the curve is loaded.
    // uses-cert: stamp GOLD 467F-4A64-84CE-C994
    CommandKind operator()(const ChangeFeature& /*wanted*/) const
    {
        return CommandKind::Curve;
    }

    /// The sound of a source has a wait of its own, with no kind for it.
    // uses-cert: stamp GOLD 853D-C999-6495-DAB4
    CommandKind operator()(const ApplySourceSound& /*wanted*/) const
    {
        return CommandKind::Other;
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
