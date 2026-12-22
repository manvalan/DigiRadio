// uses-cert: stamp-file GOLD A324-BD7C-9E47-E324
/// @file
/// Alternative frequencies.

#include "radio/af_collector.hpp"

#include "radio/rds_characters.hpp"

namespace radio {

// uses-cert: stamp GOLD D134-31CB-EDF4-45F3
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

// uses-cert: stamp GOLD EB9A-DF42-D43B-CF1B
void AfCollector::add(std::uint8_t code) noexcept
{
    if (code >= kAfFirstCode && code <= kAfLastCode) {
        list_.add(core::Frequency<core::kHz>{kAfBaseKhz +
                                             code * kAfStepKhz});
    }
}

// uses-cert: stamp GOLD 47F5-AF7D-259E-F223
AfList AfCollector::list() const noexcept
{
    return list_;
}

// uses-cert: stamp GOLD 1955-AD19-6C88-C2E4
void AfCollector::reset() noexcept
{
    list_ = AfList{};
}

}  // namespace radio
