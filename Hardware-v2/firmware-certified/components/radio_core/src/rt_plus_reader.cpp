// uses-cert: stamp-file GOLD 748C-A5D9-D424-FE42
/// @file
/// RadioText Plus.

#include "radio/rt_plus_reader.hpp"

#include <algorithm>

namespace radio {

namespace {

/// Whether blocks B and D, and C, arrived without errors.
// uses-cert: stamp GOLD CA6A-DE57-AC0A-3189
bool isClean(const RdsGroup& group, RdsBlockId block) noexcept
{
    return group.quality(block) == BlockQuality::Clean;
}

/// The 35 bits of the two tags: the end of B, then C and D.
// uses-cert: stamp GOLD 863B-F763-3F4A-E225
std::uint64_t tagBits(const RdsGroup& group) noexcept
{
    const std::uint64_t high =
        group.word(RdsBlockId::B).value & kRtPlusHighMask;
    const std::uint64_t middle = group.word(RdsBlockId::C).value;
    return (high << kRtPlusBlockBShift) | (middle << kRtPlusBlockCShift) |
           group.word(RdsBlockId::D).value;
}

/// The bits from shift under the mask.
// uses-cert: stamp GOLD 7F48-F07A-FB95-06F1
std::uint8_t field(std::uint64_t bits, unsigned shift,
                   unsigned mask) noexcept
{
    return static_cast<std::uint8_t>((bits >> shift) & mask);
}

/// The two tags; the length is sent as length - 1.
// uses-cert: stamp GOLD 9E4B-BC38-6D18-ACAD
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
// uses-cert: stamp GOLD 7629-8797-5C03-703A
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

// uses-cert: stamp GOLD 38D3-B3BB-0A64-DE18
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

// uses-cert: stamp GOLD 8147-9821-993D-3BF5
void RtPlusReader::announce(const RdsGroup& group) noexcept
{
    const auto code = static_cast<std::uint8_t>(
        group.word(RdsBlockId::B).value & kOdaCarrierMask);
    if (group.word(RdsBlockId::D).value == kRtPlusAid && code != 0 &&
        code != kOdaCarrierMask) {
        carrier_ = RdsGroupCode{code};
    }
}

// uses-cert: stamp GOLD AE4D-3C90-4826-7E21
void RtPlusReader::keep(const RdsGroup& group) noexcept
{
    tags_ = tagsOf(tagBits(group));
    running_ =
        (group.word(RdsBlockId::B).value & kRtPlusRunningBit) != 0;
}

// uses-cert: stamp GOLD CB35-0EBE-32F6-F65B
RtPlusItem RtPlusReader::item(
    std::span<const std::byte> radioText) const noexcept
{
    if (!running_) {
        return {};
    }
    return {taggedAs(kRtPlusTitle, tags_, radioText),
            taggedAs(kRtPlusArtist, tags_, radioText)};
}

// uses-cert: stamp GOLD 22E9-08B5-33CE-B668
void RtPlusReader::invalidate() noexcept
{
    tags_ = {};
    running_ = false;
}

// uses-cert: stamp GOLD 59B4-73A3-C8AC-B30C
void RtPlusReader::reset() noexcept
{
    invalidate();
    carrier_.reset();
}

}  // namespace radio
