// uses-cert: stamp-file GOLD 2F1E-C8A9-A4D0-583B
/// @file
/// Port of a job whose result belongs to what the radio plays.
#pragma once

#include "radio/chip_work.hpp"
#include "radio/listening.hpp"

namespace radio {

/// A periodic job that drops its result when the programme changes.
// uses-cert: stamp GOLD D6B7-DE04-38C1-6AAC
class IFollowingWork : public IChipWork {
public:
    /// Takes note of what plays now, without using the chip.
    virtual void follow(const Listening& now) = 0;
};

}  // namespace radio
