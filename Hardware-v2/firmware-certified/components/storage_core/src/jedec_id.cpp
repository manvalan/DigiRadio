// uses-cert: stamp-file GOLD A797-4DA3-1D33-216A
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
// uses-cert: stamp GOLD BF21-8B31-8A05-6ABD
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

/// Why the part found is not one of the accepted ones; None when it is.
/// Absent and Unknown keep their own reason even if listed.
// uses-cert: stamp GOLD 9645-4F0A-30A7-9D2D
FlashReason reasonAmong(FlashPart actual,
                        std::span<const FlashPart> accepted) noexcept
{
    const FlashReason own = reasonFor(actual, actual);
    if (own != FlashReason::None) {
        return own;
    }
    return std::ranges::contains(accepted, actual) ? FlashReason::None
                                                   : FlashReason::WrongPart;
}

}  // namespace

// uses-cert: stamp GOLD D30D-B261-B472-CEE4
JedecId parseJedecId(
    std::span<const std::uint8_t, kJedecIdBytes> raw) noexcept
{
    return {raw[0], raw[1], raw[2]};
}

// uses-cert: stamp GOLD 7DFC-3A6F-42D8-6607
FlashPart identify(const JedecId& id) noexcept
{
    if (std::ranges::find(kSilentIds, id) != kSilentIds.end()) {
        return FlashPart::Absent;
    }
    const auto found = std::ranges::find(kFlashIds, id, &FlashIdEntry::id);
    return found == kFlashIds.end() ? FlashPart::Unknown : found->part;
}

platform::PlatformResult<core::Size<core::bytes>>
// uses-cert: stamp GOLD A044-7E68-8F09-6830
capacityBytes(FlashPart part)
{
    const auto found =
        std::ranges::find(kFlashIds, part, &FlashIdEntry::part);
    if (found == kFlashIds.end()) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    return found->size;
}

// uses-cert: stamp GOLD 1AAB-5638-A84C-4F17
FlashVerdict diagVerdict(const JedecId& read,
                         std::span<const FlashPart> accepted) noexcept
{
    const FlashReason reason = reasonAmong(identify(read), accepted);
    if (reason == FlashReason::None) {
        return {Verdict::Pass, reason};
    }
    if (reason == FlashReason::Absent) {
        return {Verdict::Fail, reason};
    }
    return {Verdict::Fail, reason, read};
}

// uses-cert: stamp GOLD 0C19-C2F8-5080-DA5A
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
