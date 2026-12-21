// uses-cert: stamp-file GOLD E420-C49A-07A3-F656
/// @file
/// Recognition of the flash parts by their JEDEC ID.
#include "storage/jedec_id.hpp"

#include <algorithm>
#include <array>

#include "storage/flash_ids.hpp"

namespace storage {
namespace {

/// The answers of a bus on which no flash drives the line.
constexpr auto kSilentIds = std::to_array<JedecId>({
    {kBlankHigh, kBlankHigh, kBlankHigh},
    {kBlankLow, kBlankLow, kBlankLow},
});

/// Why the part found is not the wanted one; None when it is.
// uses-cert: stamp GOLD 4F27-FC0E-9A2A-7647
FlashReason reasonFor(FlashPart actual, FlashPart wanted) noexcept
{
    if (actual == FlashPart::Absent) {
        return FlashReason::Absent;
    }
    if (actual == FlashPart::Unknown) {
        return FlashReason::UnknownPart;
    }
    return actual == wanted ? FlashReason::None : FlashReason::WrongPart;
}

}  // namespace

// uses-cert: stamp GOLD 0F85-4709-1512-884B
JedecId parseJedecId(
    std::span<const std::uint8_t, kJedecIdBytes> raw) noexcept
{
    return {raw[0], raw[1], raw[2]};
}

// uses-cert: stamp GOLD C87E-B9D2-F84A-EC08
FlashPart identify(const JedecId& id) noexcept
{
    if (std::ranges::find(kSilentIds, id) != kSilentIds.end()) {
        return FlashPart::Absent;
    }
    const auto found = std::ranges::find(kFlashIds, id, &FlashIdEntry::id);
    return found == kFlashIds.end() ? FlashPart::Unknown : found->part;
}

// uses-cert: stamp GOLD 8CCB-0FC3-D9E7-AF34
platform::PlatformResult<std::uint32_t> capacityBytes(FlashPart part)
{
    const auto found =
        std::ranges::find(kFlashIds, part, &FlashIdEntry::part);
    if (found == kFlashIds.end()) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    return found->bytes;
}

// uses-cert: stamp GOLD 08EA-774A-07F9-27EC
FlashVerdict diagVerdict(const JedecId& read, FlashPart wanted) noexcept
{
    const FlashReason reason = reasonFor(identify(read), wanted);
    if (reason == FlashReason::None) {
        return {Verdict::Pass, reason};
    }
    if (reason == FlashReason::Absent) {
        return {Verdict::Fail, reason};
    }
    return {Verdict::Fail, reason, read};
}

// uses-cert: stamp GOLD BEC1-53BD-B990-B864
platform::PlatformStatus expectPart(FlashPart actual, FlashPart wanted)
{
    const FlashReason reason = reasonFor(actual, wanted);
    if (reason == FlashReason::None) {
        return {};
    }
    return std::unexpected{reason == FlashReason::Absent
                               ? platform::PlatformError::Nack
                               : platform::PlatformError::BadArgument};
}

}  // namespace storage
