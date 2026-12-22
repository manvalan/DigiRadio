// uses-cert: stamp-file GOLD BA66-98BB-FB60-68C6
/// @file
/// One FM seek on the chip: start it, look at it, stop it.
#pragma once

#include "radio/radio_error.hpp"
#include "radio/seek_types.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// The seek commands of the chip. Needs the FM application booted.
// uses-cert: stamp GOLD 1943-E35F-64D1-4B97
class FmSeekLink {
public:
    /// The way to the FM commands.
    explicit FmSeekLink(const TunerLink& link) noexcept;

    /// Clears the old STC and starts a seek.
    [[nodiscard]] RadioStatus begin(SeekWay way, SeekWrap wrap);

    /// Reads where the seek stands; it does not acknowledge STC.
    [[nodiscard]] RadioResult<SeekReading> read();

    /// Aborts the seek and waits for the chip to stop.
    [[nodiscard]] RadioStatus cancel();

private:
    TunerLink link_;
};

}  // namespace radio
