// uses-cert: stamp-file GOLD 147C-DF08-0DF0-9A22
/// @file
/// Identity of a SPI flash as its JEDEC ID states it, and the diagnostic
/// verdict that compares it with the part the board should carry.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "storage/jedec_id_constants.hpp"

namespace storage {

/// The three bytes that the Read Identification command answers.
// uses-cert: stamp GOLD 82DA-7765-BF6D-57C0
struct JedecId {
    /// Manufacturer byte.
    std::uint8_t manufacturer;
    /// Memory type byte.
    std::uint8_t type;
    /// Capacity byte.
    std::uint8_t capacity;

    /// Equal when all three bytes are.
    bool operator==(const JedecId&) const = default;
};

/// Flash part that a JEDEC ID names.
enum class FlashPart : std::uint8_t {
    /// GigaDevice GD25Q128.
    Gd25q128,
    /// Winbond W25Q16JW.
    W25q16jw,
    /// Winbond W25Q128JV.
    W25q128jv,
    /// Nothing answers: all bytes FF or all 00.
    Absent,
    /// Something answers, but it is not a known part.
    Unknown,
};

/// One known part: the ID it answers, its name and its size.
// uses-cert: stamp GOLD DED2-199C-0F85-B0D0
struct FlashIdEntry {
    /// Its JEDEC ID.
    JedecId id;
    /// Its name.
    FlashPart part;
    /// Its size.
    core::Size<core::bytes> size;
};

/// Result of the flash diagnostic.
enum class Verdict : std::uint8_t {
    /// The wanted part answered.
    Pass,
    /// It did not; see the reason.
    Fail,
};

/// Why the flash diagnostic failed.
enum class FlashReason : std::uint8_t {
    /// It did not fail.
    None,
    /// Nothing answers.
    Absent,
    /// An ID that is not in the list of known parts.
    UnknownPart,
    /// A known part, but not the wanted one, as when U3 and U7 are swapped.
    WrongPart,
};

/// Verdict of the diagnostic and its reason.
// uses-cert: stamp GOLD 09FF-99CA-02BF-BFAB
struct FlashVerdict {
    /// Pass only for the wanted part.
    Verdict verdict;
    /// None when the verdict is Pass.
    FlashReason reason;
    /// The bytes read, for UnknownPart and WrongPart; zero otherwise.
    JedecId readId{};
};

/// The ID held by the answer, in the order the flash sends it.
[[nodiscard]] JedecId parseJedecId(
    std::span<const std::uint8_t, kJedecIdBytes> raw) noexcept;

/// Part named by the ID.
[[nodiscard]] FlashPart identify(const JedecId& id) noexcept;

/// Size of the part. Absent and Unknown fail with BadArgument.
[[nodiscard]] platform::PlatformResult<core::Size<core::bytes>>
capacityBytes(FlashPart part);

/// Verdict on the ID read where one of the accepted parts should be, as
/// U3 accepts a GD25Q128 or a W25Q128JV. A known part that is not listed
/// fails with WrongPart; Absent and Unknown fail with their own reason.
[[nodiscard]] FlashVerdict diagVerdict(
    const JedecId& read, std::span<const FlashPart> accepted) noexcept;

/// Succeeds only when the verdict passes. An Absent part fails with Nack,
/// an unknown or different one with BadArgument.
[[nodiscard]] platform::PlatformStatus expectPart(FlashPart actual,
                                                  FlashPart wanted);

}  // namespace storage
