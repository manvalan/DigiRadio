// uses-cert: stamp-file GOLD D613-2BB1-87EF-1BBA
/// @file
/// The reason of the return from a sleep, kept through the restart
/// (tasto-lungo-sonno.md, P8, condition 1 of the Architetto on P8).
#pragma once

#include <cstdint>
#include <optional>

#include "power/sleep_types.hpp"

namespace power {

/// Notes why the radio comes back from a sleep, and says why it came back
/// before this boot.
// uses-cert: stamp GOLD A83E-D7DC-1D35-A585
class ISleepRecord {
public:
    /// Implementations are released through this interface.
    virtual ~ISleepRecord() = default;

    /// Keeps the reason for the next boot.
    virtual void note(SleepReturn why) noexcept = 0;

    /// The reason the previous run kept, if it kept a valid one.
    [[nodiscard]] virtual std::optional<SleepReturn> lastReturn()
        const noexcept = 0;
};

/// The words of the retained memory that keep the reason.
// uses-cert: stamp GOLD A48F-E59D-AFA4-B563
struct RetainedSleep {
    /// kSleepRetainedMagic when the value was written by this firmware.
    std::uint32_t magic;
    /// The SleepReturn, as its number.
    std::uint8_t value;
};

/// The record over the retained memory, which outlives it. At its
/// construction, once per boot, it copies the kept reason to RAM and only
/// then clears the memory: the reason stays readable until the next
/// restart, and a power-on shows none.
// uses-cert: stamp GOLD 95AA-5CE5-3C82-5709
class RetainedSleepRecord final : public ISleepRecord {
public:
    /// Copies the kept reason, then clears the memory.
    explicit RetainedSleepRecord(RetainedSleep& kept) noexcept;

    /// Writes the reason, marked, into the memory.
    void note(SleepReturn why) noexcept override;

    /// The reason copied at the construction.
    [[nodiscard]] std::optional<SleepReturn> lastReturn()
        const noexcept override;

private:
    RetainedSleep& kept_;
    std::optional<SleepReturn> atBoot_;
};

}  // namespace power
