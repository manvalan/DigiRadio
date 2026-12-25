// uses-cert: stamp-file GOLD 512A-601D-08B3-6E42
/// @file
/// Closing and lowering pass; everything else opens.

#include "dsp/sound_gate.hpp"

#include <array>
#include <utility>
#include <variant>

namespace dsp {

namespace {

/// Answers whether one command opens the sound. The template is the answer
/// to every command without its own: refused by default.
// uses-cert: stamp GOLD FCB9-41F0-49C8-C9BA
struct Opens {
    /// What the chip holds; it must outlive the answer.
    const HeldLevels& levels;

    /// Any command not named below.
    template <class Command>
    // uses-cert: stamp GOLD 815B-F278-7160-D3F3
    bool operator()(const Command& /*wanted*/) const
    {
        return true;
    }

    /// A mute only closes.
    // uses-cert: stamp GOLD 0090-3857-C4B2-D68E
    bool operator()(const Mute& /*wanted*/) const { return false; }

    /// A volume passes only below the current one.
    // uses-cert: stamp GOLD CB36-D5A3-A80A-4D7C
    bool operator()(const SetVolumeDb& wanted) const
    {
        return !levels.volume || !(wanted.db < levels.volume->decibels());
    }

    /// An input passes only below the trim it has.
    // uses-cert: stamp GOLD 3D42-5292-6F59-BBC1
    bool operator()(const SetSourceTrim& wanted) const
    {
        const auto at = std::to_underlying(wanted.input);
        return !levels.mixer
            || !(wanted.gain.decibels()
                 < levels.mixer->trims[at].decibels());
    }

    /// A path command answers for itself.
    // uses-cert: stamp GOLD 928D-A749-679A-3CA7
    bool operator()(const PathCommand& wanted) const
    {
        return std::visit(*this, wanted);
    }

    /// Muting the output closes.
    // uses-cert: stamp GOLD EBC5-5DDA-5FFB-8737
    bool operator()(const SetOutputMute& wanted) const
    {
        return wanted.state != MuteState::Muted;
    }

    /// Ducking lowers; putting the programme back raises.
    // uses-cert: stamp GOLD 3D77-6984-487E-5614
    bool operator()(const SetDucking& wanted) const
    {
        return wanted.state != DuckState::On;
    }
};

static_assert(std::to_underlying(TrimInput::Esp32) + 1 == kMixerStripCount,
              "a trim of the chip for each trimmed input, by its value");

/// The errors, in the order of HoldReason.
constexpr std::array kHeldErrors{DspError::HeldStopping,
    DspError::HeldSleepFade, DspError::HeldDspDownload, DspError::HeldOta,
    DspError::HeldRestart, DspError::HeldStandby};

static_assert(kHeldErrors.size()
                  == std::to_underlying(HoldReason::Standby) + 1,
              "every reason needs its error");

}  // namespace

// uses-cert: stamp GOLD E5C3-3FC9-365D-B5C3
bool opensSound(const AudioCommand& command, const HeldLevels& levels)
{
    return std::visit(Opens{levels}, command);
}

// uses-cert: stamp GOLD 4DC5-57E6-4035-B945
DspError heldError(HoldReason reason) noexcept
{
    return kHeldErrors.at(std::to_underlying(reason));
}

}  // namespace dsp
