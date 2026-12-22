// uses-cert: stamp-file GOLD 1E3F-3BAE-B9F5-D0F6
/// @file
/// Port of a job whose result belongs to what the radio plays.
#pragma once

#include "core/quantity.hpp"
#include "radio/chip_work.hpp"
#include "radio/listening.hpp"
#include "radio/radio_command.hpp"

namespace radio {

/// A periodic job that drops its result when the programme changes.
// uses-cert: stamp GOLD B5B5-4BE0-06EC-8C2E
class IFollowingWork : public IChipWork {
public:
    /// Takes note of what plays now, without using the chip.
    virtual void follow(const Listening& now) = 0;

    /// Time to its next turn; the usual one unless the job is in a hurry.
    // uses-cert: stamp GOLD 4A32-13FA-A1DD-6EC0
    [[nodiscard]] virtual core::Delay<core::ms> period(
        core::Delay<core::ms> usual) const
    {
        return usual;
    }

    /// A user command is about to run; uses no chip.
    // uses-cert: stamp GOLD E9B2-57E0-A6BE-B276
    virtual void prepareFor(const RadioCommand&) {}

    /// Whether it holds the chip away from what the user chose: then it
    /// gets a turn before a user command.
    // uses-cert: stamp GOLD 4FFE-2979-987B-6386
    [[nodiscard]] virtual bool isBusy() const { return false; }
};

}  // namespace radio
