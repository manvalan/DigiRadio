// uses-cert: stamp-file GOLD 51F6-2833-5DAC-635E
/// @file
/// Closing and lowering pass; everything else opens.

#include "dsp/sound_gate.hpp"

#include <array>
#include <utility>
#include <variant>

#include "dsp/scene_lowering.hpp"

namespace dsp {

namespace {

/// Answers whether one command opens the sound. The template is the answer
/// to every command without its own: refused by default.
// uses-cert: stamp GOLD E590-B950-4C36-651C
struct Opens {
    /// Volume on the chip, nothing when unknown.
    std::optional<double> currentDb;
    /// Trims of the inputs, null when unknown.
    const MixerChipState* chip;
    /// The scene that plays, null when unknown.
    const mixer::MixScene* playing;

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
    // uses-cert: stamp GOLD 017E-6540-4666-9E4B
    bool operator()(const SetVolumeDb& wanted) const
    {
        return !currentDb || !(wanted.db < *currentDb);
    }

    /// A path command answers for itself.
    // uses-cert: stamp GOLD 928D-A749-679A-3CA7
    bool operator()(const PathCommand& wanted) const
    {
        return std::visit(*this, wanted);
    }

    /// An input passes only below the trim it has.
    // uses-cert: stamp GOLD 730A-4A09-2581-5C9B
    bool operator()(const SetSourceTrim& wanted) const
    {
        return chip == nullptr
            || !(wanted.gain.decibels()
                < chip->trims[std::to_underlying(wanted.input)].decibels());
    }

    /// A change of strips passes when it only closes or lowers; a scene, a
    /// curve and a correction may raise.
    // uses-cert: stamp GOLD D37C-A069-7DEB-2033
    bool operator()(const mixer::MixCommand& wanted) const
    {
        const auto* edit = std::get_if<mixer::EditScene>(&wanted);
        if (edit == nullptr) {
            return true;
        }
        return !mixer::scene::onlyLowers(edit->changes, playing);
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

/// The errors, in the order of HoldReason.
constexpr std::array kHeldErrors{DspError::HeldStopping,
    DspError::HeldSleepFade, DspError::HeldDspDownload, DspError::HeldOta,
    DspError::HeldRestart};

static_assert(kHeldErrors.size()
                  == std::to_underlying(HoldReason::Restart) + 1,
              "every reason needs its error");

}  // namespace

// uses-cert: stamp GOLD 16C2-2112-0A6E-2891
bool opensSound(const AudioCommand& command,
    std::optional<double> currentDb, const MixerChipState* chip,
    const mixer::MixScene* playing)
{
    return std::visit(Opens{currentDb, chip, playing}, command);
}

// uses-cert: stamp GOLD 4DC5-57E6-4035-B945
DspError heldError(HoldReason reason) noexcept
{
    return kHeldErrors.at(std::to_underlying(reason));
}

}  // namespace dsp
