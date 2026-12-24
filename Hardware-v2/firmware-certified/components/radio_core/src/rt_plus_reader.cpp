// uses-cert: stamp-file GOLD 441B-B512-8CD4-C33F
/// @file
/// RadioText Plus.

#include "radio/rt_plus_reader.hpp"

#include <algorithm>

namespace radio {

namespace {

/// Whether blocks B and D, and C, arrived without errors.
// uses-cert: stamp GOLD 406D-D882-17B8-19FC
bool isClean(const RdsGroup& group, RdsBlockId block) noexcept
{
    return group.quality(block) == BlockQuality::Clean;
}

/// The 35 bits of the two tags: the end of B, then C and D.
// uses-cert: stamp GOLD 416F-698B-B275-14D9
std::uint64_t tagBits(const RdsGroup& group) noexcept
{
    const std::uint64_t high =
        group.word(RdsBlockId::B).value & kRtPlusHighMask;
    const std::uint64_t middle = group.word(RdsBlockId::C).value;
    return (high << kRtPlusBlockBShift) | (middle << kRtPlusBlockCShift) |
           group.word(RdsBlockId::D).value;
}

/// The bits from shift under the mask.
// uses-cert: stamp GOLD 09C0-A323-F7B1-E65E
std::uint8_t field(std::uint64_t bits, unsigned shift,
                   unsigned mask) noexcept
{
    return static_cast<std::uint8_t>((bits >> shift) & mask);
}

/// The two tags; the length is sent as length - 1.
// uses-cert: stamp GOLD E953-7BD3-52FE-C044
std::array<RtPlusTag, kRtPlusTagCount> tagsOf(std::uint64_t bits) noexcept
{
    const std::size_t first =
        field(bits, kRtPlusLengthShift1, kRtPlusSixBits);
    const std::size_t second =
        field(bits, kRtPlusLengthShift2, kRtPlusFiveBits);
    return {{{field(bits, kRtPlusTypeShift1, kRtPlusSixBits),
              field(bits, kRtPlusStartShift1, kRtPlusSixBits), first + 1},
             {field(bits, kRtPlusTypeShift2, kRtPlusSixBits),
              field(bits, kRtPlusStartShift2, kRtPlusSixBits), second + 1}}};
}

/// The characters of the tag of this content, when it is in the text.
// uses-cert: stamp GOLD C014-F249-AF47-8230
std::optional<RadioText> taggedAs(
    std::uint8_t content,
    const std::array<RtPlusTag, kRtPlusTagCount>& tags,
    std::span<const std::byte> text) noexcept
{
    const auto* const tag =
        std::ranges::find(tags, content, &RtPlusTag::content);
    if (tag == tags.end() || tag->start >= text.size()) {
        return std::nullopt;
    }
    return RadioText::fromEbuLatin(text.subspan(
        tag->start, std::min(tag->length, text.size() - tag->start)));
}

}  // namespace

// uses-cert: stamp GOLD B4E0-05D1-C4A2-88B2
void RtPlusReader::apply(const RdsGroup& group) noexcept
{
    if (!isClean(group, RdsBlockId::B) || !isClean(group, RdsBlockId::D)) {
        return;
    }
    if (group.code() == kRdsOdaGroup) {
        announce(group);
        return;
    }
    if (group.code() == carrier_ && isClean(group, RdsBlockId::C)) {
        keep(group);
    }
}

// uses-cert: stamp GOLD FA7E-D279-6AEC-79CE
void RtPlusReader::announce(const RdsGroup& group) noexcept
{
    const auto code = static_cast<std::uint8_t>(
        group.word(RdsBlockId::B).value & kOdaCarrierMask);
    if (group.word(RdsBlockId::D).value == kRtPlusAid && code != 0 &&
        code != kOdaCarrierMask) {
        carrier_ = RdsGroupCode{code};
    }
}

// uses-cert: stamp GOLD B531-7C8F-F5B8-7DE6
void RtPlusReader::keep(const RdsGroup& group) noexcept
{
    tags_ = tagsOf(tagBits(group));
    running_ =
        (group.word(RdsBlockId::B).value & kRtPlusRunningBit) != 0;
}

// uses-cert: stamp GOLD 90E5-F481-67A0-F0EF
RtPlusItem RtPlusReader::item(
    std::span<const std::byte> radioText) const noexcept
{
    if (!running_) {
        return {};
    }
    return {taggedAs(kRtPlusTitle, tags_, radioText),
            taggedAs(kRtPlusArtist, tags_, radioText)};
}

// uses-cert: stamp GOLD FBDC-6CBD-A4FD-2918
void RtPlusReader::invalidate() noexcept
{
    tags_ = {};
    running_ = false;
}

// uses-cert: stamp GOLD 4AE5-C5FB-2721-8745
void RtPlusReader::reset() noexcept
{
    invalidate();
    carrier_.reset();
}

}  // namespace radio
