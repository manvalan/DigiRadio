// uses-cert: stamp-file GOLD A14E-AFA4-3076-7980
/// @file
/// Recognition of the flash parts by their JEDEC ID.
#include "storage/jedec_id.hpp"

#include <algorithm>
#include <array>

#include "storage/flash_ids.hpp"

namespace storage {
namespace {

/// What is known about one part.
// uses-cert: stamp GOLD 464C-F951-2E06-4EE6
struct KnownPart {
    /// Its JEDEC ID.
    JedecId id;
    /// Its name.
    FlashPart part;
    /// Its size.
    std::uint32_t bytes;
};

/// The parts that the boards carry.
constexpr auto kKnownParts = std::to_array<KnownPart>({
    {{kMakerGigaDevice, kTypeQ, kCapacity128Mbit},
     FlashPart::Gd25q128,
     kGd25q128Bytes},
    {{kMakerWinbond, kTypeJw, kCapacity16Mbit},
     FlashPart::W25q16jw,
     kW25q16jwBytes},
    {{kMakerWinbond, kTypeQ, kCapacity128Mbit},
     FlashPart::W25q128jv,
     kW25q128jvBytes},
});

/// The answers of a bus on which no flash drives the line.
constexpr auto kSilentIds = std::to_array<JedecId>({
    {kBlankHigh, kBlankHigh, kBlankHigh},
    {kBlankLow, kBlankLow, kBlankLow},
});

}  // namespace

// uses-cert: stamp GOLD 0F85-4709-1512-884B
JedecId parseJedecId(
    std::span<const std::uint8_t, kJedecIdBytes> raw) noexcept
{
    return {raw[0], raw[1], raw[2]};
}

// uses-cert: stamp GOLD 96CE-A81C-94DB-B4AC
FlashPart identify(const JedecId& id) noexcept
{
    if (std::ranges::find(kSilentIds, id) != kSilentIds.end()) {
        return FlashPart::Absent;
    }
    const auto found = std::ranges::find(kKnownParts, id, &KnownPart::id);
    return found == kKnownParts.end() ? FlashPart::Unknown : found->part;
}

// uses-cert: stamp GOLD D074-C034-D453-E008
platform::PlatformResult<std::uint32_t> capacityBytes(FlashPart part)
{
    const auto found =
        std::ranges::find(kKnownParts, part, &KnownPart::part);
    if (found == kKnownParts.end()) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    return found->bytes;
}

// uses-cert: stamp GOLD 822F-6DB2-ED69-3F29
FlashVerdict diagVerdict(FlashPart actual, FlashPart wanted) noexcept
{
    if (actual == FlashPart::Absent) {
        return {Verdict::Fail, FlashReason::Absent};
    }
    if (actual == FlashPart::Unknown) {
        return {Verdict::Fail, FlashReason::UnknownPart};
    }
    if (actual != wanted) {
        return {Verdict::Fail, FlashReason::WrongPart};
    }
    return {Verdict::Pass, FlashReason::None};
}

// uses-cert: stamp GOLD 91DB-E1F3-0604-F610
platform::PlatformStatus expectPart(FlashPart actual, FlashPart wanted)
{
    const FlashVerdict found = diagVerdict(actual, wanted);
    if (found.verdict == Verdict::Pass) {
        return {};
    }
    return std::unexpected{found.reason == FlashReason::Absent
                               ? platform::PlatformError::Nack
                               : platform::PlatformError::BadArgument};
}

}  // namespace storage
