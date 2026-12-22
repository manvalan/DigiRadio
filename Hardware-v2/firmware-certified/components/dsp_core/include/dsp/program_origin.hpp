// uses-cert: stamp-file GOLD 875F-55AD-C808-1705
/// @file
/// Where the program on the DSP comes from.
#pragma once

#include <atomic>
#include <cstdint>

namespace dsp {

/// Origin of the running program.
enum class ProgramOrigin : std::uint8_t {
    /// The image of the firmware: its cell map holds.
    Firmware,
    /// Anything a bridge client sent: the cell map does not hold.
    Foreign,
};

/// Memory of the program origin, shared between tasks.
// uses-cert: stamp GOLD 36C0-39E5-90D6-7DD4
class IProgramOrigin {
public:
    /// Lets the concrete tracker release its resources.
    virtual ~IProgramOrigin() = default;

    /// A program other than the firmware's may be on the chip.
    virtual void markForeign() = 0;

    /// The firmware has downloaded its own program.
    virtual void firmwareLoaded() = 0;

    /// The origin now.
    [[nodiscard]] virtual ProgramOrigin origin() const = 0;
};

/// Origin kept in one atomic: any task may ask.
// uses-cert: stamp GOLD A374-AB8B-B561-FB64
class ProgramOriginTracker final : public IProgramOrigin {
public:
    /// Marks the program as foreign.
    // uses-cert: stamp GOLD E66C-500E-599E-FDC1
    void markForeign() override { origin_ = ProgramOrigin::Foreign; }

    /// Marks the program as the firmware's.
    // uses-cert: stamp GOLD 0E6E-9722-16B7-09A5
    void firmwareLoaded() override { origin_ = ProgramOrigin::Firmware; }

    /// The origin now.
    // uses-cert: stamp GOLD 37F8-D8B4-FA46-3156
    [[nodiscard]] ProgramOrigin origin() const override
    {
        return origin_.load();
    }

private:
    std::atomic<ProgramOrigin> origin_{ProgramOrigin::Firmware};
};

}  // namespace dsp
