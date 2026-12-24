// uses-cert: stamp-file GOLD 38D6-A398-9370-936E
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
// uses-cert: stamp GOLD 8005-66D3-058E-7E90
class ITrimGate {
public:
    virtual ~ITrimGate() = default;

    /// What may be done now.
    [[nodiscard]] virtual TrimPermit permit() const = 0;
};

/// What a glide uses. Both must outlive it.
// uses-cert: stamp GOLD E76A-0A95-A08A-A9F0
struct TrimGlidePorts {
    /// Writer of the trim cells.
    SourceTrims& trims;
    /// Asked before every write.
    const ITrimGate& gate;
};

/// Moves the trim of one input to a wanted gain. Only the DSP task may use
/// it.
// uses-cert: stamp GOLD D7AE-895B-4739-6433
class TrimGlide {
public:
    /// Starts idle at the gain the chip holds for the input.
    // uses-cert: stamp GOLD D17C-2E68-0F7E-7137
    TrimGlide(TrimGlidePorts ports, const SetSourceTrim& held) noexcept
        : ports_(ports), held_(held), target_(held.gain) {}

    /// Goes to this gain from where it is now.
    // uses-cert: stamp GOLD 95BC-A6B5-2591-6FCA
    void aim(TrimGain wanted) { target_ = wanted; }

    /// Someone else wrote this gain: the course ends here.
    void assume(TrimGain held);

    /// Writes the next step, if one is due and the gate permits. A failed
    /// write is returned and ends the course at the last gain written.
    std::expected<void, DspError> step();

    /// Whether there is nothing left to write.
    // uses-cert: stamp GOLD 149B-1373-2778-12D3
    [[nodiscard]] bool idle() const
    {
        return held_.gain.decibels() == target_.decibels();
    }

    /// The gain last written or assumed.
    // uses-cert: stamp GOLD F97C-0B95-E6C6-70C2
    [[nodiscard]] TrimGain gain() const { return held_.gain; }

private:
    [[nodiscard]] std::expected<TrimGain, DspError> next() const;
    std::expected<void, DspError> write(TrimGain gain);

    TrimGlidePorts ports_;
    SetSourceTrim held_;
    TrimGain target_;
};

}  // namespace dsp
