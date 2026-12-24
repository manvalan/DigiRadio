// uses-cert: stamp-file GOLD FC1A-4423-973E-B854
/// @file
/// The segments of a RadioText.

#include "radio/rt_buffer.hpp"

#include <algorithm>

#include "radio/rds_characters.hpp"

namespace radio {

namespace {

/// The worst quality of the blocks that carry the segment.
// uses-cert: stamp GOLD 6EEC-5FB3-2D5C-9BF3
BlockQuality qualityOf(const RdsGroup& group) noexcept
{
    const BlockQuality worst = std::max(group.quality(RdsBlockId::B),
                                        group.quality(RdsBlockId::D));
    return group.code().isVersionB()
               ? worst
               : std::max(worst, group.quality(RdsBlockId::C));
}

/// Fills the characters: C then D for 2A, D alone for 2B.
// uses-cert: stamp GOLD E967-F35E-3E63-9040
void readCharacters(const RdsGroup& group, RtSegment& segment) noexcept
{
    const auto last = charactersOf(group.word(RdsBlockId::D));
    std::ranges::copy(
        last, segment.characters.begin() + (segment.width - last.size()));
    if (!group.code().isVersionB()) {
        std::ranges::copy(charactersOf(group.word(RdsBlockId::C)),
                          segment.characters.begin());
    }
}

/// The characters of the segment that count.
// uses-cert: stamp GOLD A383-BB07-502E-3EE2
std::span<const std::byte> charactersOf(const RtSegment& segment) noexcept
{
    return std::span(segment.characters).first(segment.width);
}

}  // namespace

// uses-cert: stamp GOLD CDAD-856C-7DFE-2619
RtSegment segmentOf(const RdsGroup& group) noexcept
{
    RtSegment segment{
        .index = group.word(RdsBlockId::B).value & kRtSegmentMask,
        .width = group.code().isVersionB() ? kRtWidthB : kRtWidthA,
        .quality = qualityOf(group)};
    readCharacters(group, segment);
    return segment;
}

// uses-cert: stamp GOLD 014A-CF35-2410-3CEB
void RtBuffer::take(const RtSegment& segment) noexcept
{
    if (segment.quality == BlockQuality::Rejected) {
        return;
    }
    if (segment.quality == BlockQuality::Clean || repeats(segment)) {
        accept(segment);
        return;
    }
    hold(segment);
}

// uses-cert: stamp GOLD DBA2-8EE6-9F1E-DA08
bool RtBuffer::repeats(const RtSegment& segment) const noexcept
{
    const auto held = std::span(waiting_).subspan(
        segment.index * segment.width, segment.width);
    return pending_.test(segment.index) &&
           std::ranges::equal(held, charactersOf(segment));
}

// uses-cert: stamp GOLD 0F90-2DCC-4DCC-9DC2
void RtBuffer::accept(const RtSegment& segment) noexcept
{
    std::ranges::copy(charactersOf(segment),
                      taken_.begin() + segment.index * segment.width);
    seen_.set(segment.index);
    pending_.reset(segment.index);
}

// uses-cert: stamp GOLD 5FE9-44BE-96E3-4AA1
void RtBuffer::hold(const RtSegment& segment) noexcept
{
    std::ranges::copy(charactersOf(segment),
                      waiting_.begin() + segment.index * segment.width);
    pending_.set(segment.index);
}

// uses-cert: stamp GOLD 3BC5-017F-4381-99D6
std::optional<std::size_t> RtBuffer::wholeLength(
    std::size_t width) const noexcept
{
    for (std::size_t index = 0; index < kRtSegments; ++index) {
        if (!seen_.test(index)) {
            return std::nullopt;
        }
        const auto slot = std::span(taken_).subspan(index * width, width);
        const auto marker = std::ranges::find(slot, kRtEnd);
        if (marker != slot.end()) {
            return index * width +
                   static_cast<std::size_t>(marker - slot.begin());
        }
    }
    return kRtSegments * width;
}

// uses-cert: stamp GOLD 8DA1-95F6-B736-F07D
std::span<const std::byte> RtBuffer::characters() const noexcept
{
    return taken_;
}

// uses-cert: stamp GOLD 248A-BF09-AD49-EDA1
void RtBuffer::clear() noexcept
{
    seen_.reset();
    pending_.reset();
}

}  // namespace radio
