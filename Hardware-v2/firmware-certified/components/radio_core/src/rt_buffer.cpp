// uses-cert: stamp-file GOLD 275A-4459-FE9A-85D6
/// @file
/// The segments of a RadioText.

#include "radio/rt_buffer.hpp"

#include <algorithm>

#include "radio/rds_characters.hpp"

namespace radio {

namespace {

/// The worst quality of the blocks that carry the segment.
// uses-cert: stamp GOLD 945C-D98C-2897-EF2D
BlockQuality qualityOf(const RdsGroup& group) noexcept
{
    const BlockQuality worst = std::max(group.quality(RdsBlockId::B),
                                        group.quality(RdsBlockId::D));
    return group.code().isVersionB()
               ? worst
               : std::max(worst, group.quality(RdsBlockId::C));
}

/// Fills the characters: C then D for 2A, D alone for 2B.
// uses-cert: stamp GOLD BE61-63A6-30F9-B9D6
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
// uses-cert: stamp GOLD 8C56-2622-6129-652E
std::span<const std::byte> charactersOf(const RtSegment& segment) noexcept
{
    return std::span(segment.characters).first(segment.width);
}

}  // namespace

// uses-cert: stamp GOLD 494E-1FD4-C2DF-4898
RtSegment segmentOf(const RdsGroup& group) noexcept
{
    RtSegment segment{
        .index = group.word(RdsBlockId::B).value & kRtSegmentMask,
        .width = group.code().isVersionB() ? kRtWidthB : kRtWidthA,
        .quality = qualityOf(group)};
    readCharacters(group, segment);
    return segment;
}

// uses-cert: stamp GOLD 91F5-6085-D719-F282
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

// uses-cert: stamp GOLD 29BE-AA74-4006-45C8
bool RtBuffer::repeats(const RtSegment& segment) const noexcept
{
    const auto held = std::span(waiting_).subspan(
        segment.index * segment.width, segment.width);
    return pending_.test(segment.index) &&
           std::ranges::equal(held, charactersOf(segment));
}

// uses-cert: stamp GOLD 949E-1B19-782F-022D
void RtBuffer::accept(const RtSegment& segment) noexcept
{
    std::ranges::copy(charactersOf(segment),
                      taken_.begin() + segment.index * segment.width);
    seen_.set(segment.index);
    pending_.reset(segment.index);
}

// uses-cert: stamp GOLD B23F-85F3-E3A4-5B3F
void RtBuffer::hold(const RtSegment& segment) noexcept
{
    std::ranges::copy(charactersOf(segment),
                      waiting_.begin() + segment.index * segment.width);
    pending_.set(segment.index);
}

// uses-cert: stamp GOLD B90E-9780-26E0-C44D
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

// uses-cert: stamp GOLD DC83-9EA5-B5F2-A71E
std::span<const std::byte> RtBuffer::characters() const noexcept
{
    return taken_;
}

// uses-cert: stamp GOLD 994F-74EB-C273-BE44
void RtBuffer::clear() noexcept
{
    seen_.reset();
    pending_.reset();
}

}  // namespace radio
