// uses-cert: stamp-file GOLD C723-A844-4BC1-6CC6
/// @file
/// How far a seek has gone round the band.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "radio/seek_types.hpp"

namespace radio {

/// The way a seek has come from its first channel, summed over the seeks
/// restarted after a refusal: a seek goes round the band at most once.
// uses-cert: stamp GOLD 86AB-017A-FDB5-5CB1
class SeekCourse {
public:
    /// A course in this way, from the bottom of the band.
    explicit SeekCourse(SeekWay way) noexcept;

    /// The seek starts from here: nothing is gone yet.
    void startAt(core::Frequency<core::kHz> origin) noexcept;

    /// The chip was seen on this channel: the way to it, in the way of the
    /// seek, is added.
    void pass(core::Frequency<core::kHz> channel) noexcept;

    /// Whether the seek went past its first channel after a whole round.
    [[nodiscard]] bool isAround() const noexcept;

    /// The channel the chip was seen on last.
    [[nodiscard]] core::Frequency<core::kHz> at() const noexcept;

    /// The way of the seek.
    [[nodiscard]] SeekWay way() const noexcept;

private:
    SeekWay way_;
    std::int32_t at_;
    std::int32_t gone_ = 0;
};

}  // namespace radio
