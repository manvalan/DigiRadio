// uses-cert: stamp-file GOLD 90A1-D556-30B1-14F4
/// @file
/// The segments of a RadioText being received.
#pragma once

#include <array>
#include <bitset>
#include <cstddef>
#include <optional>
#include <span>

#include "radio/rds_group.hpp"

namespace radio {

/// One segment as read from a group.
// uses-cert: stamp GOLD 5F38-184D-D94F-0041
struct RtSegment {
    /// Its address.
    std::size_t index = 0;
    /// Characters per segment of this version.
    std::size_t width = kRtWidthA;
    /// The worst of the blocks it came from.
    BlockQuality quality = BlockQuality::Rejected;
    /// The characters; only the first width count.
    std::array<std::byte, kRtWidthA> characters{};
};

/// The segment a type 2 group carries.
[[nodiscard]] RtSegment segmentOf(const RdsGroup& group) noexcept;

/// The text so far. A corrected segment waits for a second equal read.
// uses-cert: stamp GOLD CB72-1C52-ADA5-650A
class RtBuffer {
public:
    /// Takes a segment, unless its blocks cannot be used.
    void take(const RtSegment& segment) noexcept;

    /// Length of the text when it is whole: up to the end marker, or all
    /// the segments.
    [[nodiscard]] std::optional<std::size_t> wholeLength(
        std::size_t width) const noexcept;

    /// The characters taken.
    [[nodiscard]] std::span<const std::byte> characters() const noexcept;

    /// Empties the buffer.
    void clear() noexcept;

private:
    /// Whether the segment waits and arrived again alike.
    [[nodiscard]] bool repeats(const RtSegment& segment) const noexcept;

    /// Puts the segment in the text.
    void accept(const RtSegment& segment) noexcept;

    /// Keeps the segment until it arrives again.
    void hold(const RtSegment& segment) noexcept;

    std::array<std::byte, kRtCharacters> taken_{};
    std::array<std::byte, kRtCharacters> waiting_{};
    std::bitset<kRtSegments> seen_;
    std::bitset<kRtSegments> pending_;
};

}  // namespace radio
