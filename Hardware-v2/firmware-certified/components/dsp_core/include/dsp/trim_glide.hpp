// uses-cert: stamp-file GOLD 99B9-CE64-95B6-C6A9
/// @file
/// A level trim that moves in small steps, one per period of the DSP task.
/// The trim cells have no ramp in the program.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/path_command.hpp"
#include "dsp/source_trims.hpp"

namespace dsp {

/// Whether a trim may be written now.
enum class TrimPermit : std::uint8_t { Write, Wait };

/// Says whether the chip is free for a trim. It must say Wait while the
/// source is being changed, a program is being downloaded or an orderly
/// shutdown is under way.
// uses-cert: stamp GOLD B1FF-7304-82AC-209C
class ITrimGate {
public:
    virtual ~ITrimGate() = default;

    /// What may be done now.
    [[nodiscard]] virtual TrimPermit permit() const = 0;
};

/// What a glide uses. Both must outlive it.
// uses-cert: stamp GOLD 4E44-F2BA-099D-2CC5
struct TrimGlidePorts {
    /// Writer of the trim cells.
    SourceTrims& trims;
    /// Asked before every write.
    const ITrimGate& gate;
};

/// Moves the trim of one input to a wanted gain. Only the DSP task may use
/// it.
// uses-cert: stamp GOLD 887C-5630-7228-BE4D
class TrimGlide {
public:
    /// Starts idle at the gain the chip holds for the input.
    // uses-cert: stamp GOLD 1146-4D5E-E806-46CA
    TrimGlide(TrimGlidePorts ports, const SetSourceTrim& held) noexcept
        : ports_(ports), held_(held), target_(held.gain) {}

    /// Goes to this gain from where it is now.
    // uses-cert: stamp GOLD E117-CDC8-3406-8D2A
    void aim(TrimGain wanted) { target_ = wanted; }

    /// Someone else wrote this gain: the course ends here.
    void assume(TrimGain held);

    /// Writes the next step, if one is due and the gate permits. A failed
    /// write is returned and ends the course at the last gain written.
    std::expected<void, DspError> step();

    /// Whether there is nothing left to write.
    // uses-cert: stamp GOLD 3060-8C1F-5DDB-58F1
    [[nodiscard]] bool idle() const
    {
        return held_.gain.decibels() == target_.decibels();
    }

    /// The gain last written or assumed.
    // uses-cert: stamp GOLD D2D1-79BA-BDEC-B745
    [[nodiscard]] TrimGain gain() const { return held_.gain; }

private:
    [[nodiscard]] std::expected<TrimGain, DspError> next() const;
    std::expected<void, DspError> write(TrimGain gain);

    TrimGlidePorts ports_;
    SetSourceTrim held_;
    TrimGain target_;
};

}  // namespace dsp
