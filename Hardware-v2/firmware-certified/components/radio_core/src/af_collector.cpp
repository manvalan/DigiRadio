// uses-cert: stamp-file GOLD 7722-1627-EB68-EDB3
/// @file
/// Alternative frequencies.

#include "radio/af_collector.hpp"

#include "radio/rds_characters.hpp"

namespace radio {

// uses-cert: stamp GOLD 1068-DA4D-E914-FD57
void AfCollector::apply(const RdsGroup& group) noexcept
{
    if (group.code() != kRdsAfGroup ||
        group.quality(RdsBlockId::B) != BlockQuality::Clean ||
        group.quality(RdsBlockId::C) != BlockQuality::Clean) {
        return;
    }
    const auto codes = charactersOf(group.word(RdsBlockId::C));
    const auto first = std::to_integer<std::uint8_t>(codes.front());
    // The second code after 250 is an LF/MF channel, not an FM one.
    if (first == kAfLowBandFollows) {
        return;
    }
    add(first);
    add(std::to_integer<std::uint8_t>(codes.back()));
}

// uses-cert: stamp GOLD B64A-4472-61CB-F4E8
void AfCollector::add(std::uint8_t code) noexcept
{
    if (code >= kAfFirstCode && code <= kAfLastCode) {
        list_.add(core::Frequency<core::kHz>{kAfBaseKhz +
                                             code * kAfStepKhz});
    }
}

// uses-cert: stamp GOLD 4C5D-C306-A247-9E2F
AfList AfCollector::list() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD DAC8-75F3-2001-9DD2
void AfCollector::reset() noexcept
{
    list_ = AfList{};
}

}  // namespace radio
