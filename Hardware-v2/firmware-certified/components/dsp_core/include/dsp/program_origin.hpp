// uses-cert: stamp-file GOLD CA44-32F7-AC5E-3D4C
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
// uses-cert: stamp GOLD 7FE6-0762-6278-B129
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
// uses-cert: stamp GOLD 5E7E-87FE-AB2E-21E3
class ProgramOriginTracker final : public IProgramOrigin {
public:
    /// Marks the program as foreign.
    // uses-cert: stamp GOLD 22E7-F785-8EC4-BB31
    void markForeign() override { origin_ = ProgramOrigin::Foreign; }

    /// Marks the program as the firmware's.
    // uses-cert: stamp GOLD 7821-3305-099C-20DA
    void firmwareLoaded() override { origin_ = ProgramOrigin::Firmware; }

    /// The origin now.
    // uses-cert: stamp GOLD ED34-453F-C5C2-9DD7
    [[nodiscard]] ProgramOrigin origin() const override
    {
        return origin_.load();
    }

private:
    std::atomic<ProgramOrigin> origin_{ProgramOrigin::Firmware};
};

}  // namespace dsp
