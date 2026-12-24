// uses-cert: stamp-file GOLD 9E33-B93A-099E-691C
/// @file
/// Port of a job whose result belongs to what the radio plays.
#pragma once

#include "core/quantity.hpp"
#include "radio/chip_work.hpp"
#include "radio/listening.hpp"
#include "radio/radio_command.hpp"

namespace radio {

/// A periodic job that drops its result when the programme changes.
// uses-cert: stamp GOLD E407-ECB1-BC77-35CC
class IFollowingWork : public IChipWork {
public:
    /// Takes note of what plays now, without using the chip.
    virtual void follow(const Listening& now) = 0;

    /// Time to its next turn; the usual one unless the job is in a hurry.
    // uses-cert: stamp GOLD 7CE3-F737-09E3-6D9B
    [[nodiscard]] virtual core::Delay<core::ms> period(
        core::Delay<core::ms> usual) const
    {
        return usual;
    }

    /// A user command is about to run; uses no chip.
    // uses-cert: stamp GOLD BCD6-BDF9-8C18-D419
    virtual void prepareFor(const RadioCommand&) {}

    /// Whether it holds the chip away from what the user chose: then it
    /// gets a turn before a user command.
    // uses-cert: stamp GOLD 82B9-21B6-145D-8F18
    [[nodiscard]] virtual bool isBusy() const { return false; }
};

}  // namespace radio
