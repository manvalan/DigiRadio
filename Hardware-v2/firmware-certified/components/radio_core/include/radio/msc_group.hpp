// uses-cert: stamp-file GOLD 94CC-3DA5-4959-2A64
/// @file
/// One MSC data group that carries a segment of a MOT object.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "core/bounded.hpp"
#include "core/id.hpp"
#include "radio/radio_error.hpp"
#include "radio/slide_constants.hpp"

namespace radio {

/// Data group types of MOT in header mode; the others are refused.
enum class MotGroupType : std::uint8_t { Header = 3, Body = 4 };

/// The Last bit of the session header.
enum class SegmentEnd : std::uint8_t { More, Last };

/// Segments an object may have.
// uses-cert: stamp GOLD AB4C-FFD5-1527-30AF
struct SegmentNumberRange {
    /// The first segment.
    static constexpr std::uint16_t kMin = 0;
    /// The last one an object may have.
    static constexpr std::uint16_t kMax = kMaxSlideSegments - 1;
};

/// Number of a segment inside its object, from zero.
using SegmentNumber = core::Bounded<std::uint16_t, SegmentNumberRange>;

/// Tag of the TransportId of a MOT object.
// uses-cert: stamp GOLD 1B16-C1A2-33B5-DEE2
struct TransportIdTag {
    using Rep = std::uint16_t;
};

/// Names one MOT object while it is transmitted.
using TransportId = core::Id<TransportIdTag>;

/// A sound data group. The segment points into the bytes it was read from
/// and has neither the segmentation header nor the CRC.
// uses-cert: stamp GOLD DB94-7E11-9B35-CF17
struct MscGroup {
    /// Header or body of the object.
    MotGroupType type{MotGroupType::Body};
    /// Position of the segment.
    SegmentNumber number{SegmentNumber::fixed(0)};
    /// Whether no segment follows.
    SegmentEnd end{SegmentEnd::More};
    /// The object the segment belongs to.
    TransportId id{0};
    /// The bytes of the segment.
    std::span<const std::byte> segment{};
};

/// Whether the last two bytes are the CRC of the ones before them.
[[nodiscard]] bool mscCrcMatches(std::span<const std::byte> group) noexcept;

/// The group of these bytes. BadReply when the CRC flag, the segment field
/// or the TransportId is missing, the CRC or a length is wrong, the type is
/// not one of MOT or the number is out of range.
[[nodiscard]] RadioResult<MscGroup> parseMscGroup(
    std::span<const std::byte> group) noexcept;

}  // namespace radio
