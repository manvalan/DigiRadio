// uses-cert: stamp-file GOLD 0BE4-0190-B3B1-B52B
/// @file
/// The verdict on what was read from U14.

#include "dsp/u14_classify.hpp"

#include <algorithm>

#include "dsp/u14_constants.hpp"

namespace dsp {

namespace {

/// True when every byte is the given one.
// uses-cert: stamp GOLD 17DE-A671-8733-4802
bool allAre(std::span<const std::uint8_t> content, std::uint8_t value)
{
    return std::ranges::all_of(
        content, [value](std::uint8_t byte) { return byte == value; });
}

}  // namespace

// uses-cert: stamp GOLD 907F-16EB-0AA8-A681
U14State classifyU14(const U14Sample& sample, const SelfBootImage& image)
{
    if (!sample.signature.recognised()
        || sample.content.size() != image.bytes().size()) {
        return U14State::Unreadable;
    }
    if (allAre(sample.content, 0)
        || allAre(sample.content, kU14ErasedByte)) {
        return U14State::Blank;
    }
    return std::ranges::equal(sample.content, image.bytes())
        ? U14State::Same
        : U14State::Different;
}

}  // namespace dsp
