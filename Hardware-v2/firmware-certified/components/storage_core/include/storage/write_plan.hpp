// uses-cert: stamp-file GOLD FA77-6539-6192-FD64
/// @file
/// Which erase and program operations turn the flash content into the
/// wanted one. A byte that is already right is never written again.
#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "platform/platform_error.hpp"

namespace storage {

/// Erase and program block sizes of a flash.
// uses-cert: stamp GOLD A8E2-6C5D-A5C1-BA5A
struct Geometry {
    /// Bytes that one erase clears.
    std::uint32_t sectorBytes;
    /// Bytes that one program command writes. It divides sectorBytes.
    std::uint32_t pageBytes;
};

/// Kind of a flash operation.
enum class FlashOp : std::uint8_t {
    /// Sets a whole sector to the erased value.
    EraseSector,
    /// Writes a page. It can only turn bits from 1 to 0.
    ProgramPage,
};

/// One operation of a plan.
// uses-cert: stamp GOLD 01F4-7B5C-D60B-017B
struct PlannedOp {
    /// What to do.
    FlashOp op;
    /// Sector number for EraseSector, page number for ProgramPage, both
    /// counted from the first byte of the compared data.
    std::uint32_t index;

    /// Same operation on the same block.
    [[nodiscard]] bool operator==(const PlannedOp&) const = default;
};

/// What the flash holds, what it must hold, and its block sizes.
// uses-cert: stamp GOLD 262D-252C-10F8-4721
struct PlanInput {
    /// Bytes read from the flash, starting on a sector boundary.
    std::span<const std::uint8_t> current;
    /// Bytes to leave there, as many as current.
    std::span<const std::uint8_t> wanted;
    /// Block sizes of the flash.
    Geometry geometry;
};

/// Operations, ordered by address, that turn current into wanted. An
/// identical sector gets none. A sector that needs no bit to go from 0 to
/// 1 only gets the pages that differ. Any other sector is erased, then
/// gets the pages that are not left erased. The last sector may be partial:
/// no page beyond the data is planned, but an erase still clears the whole
/// sector, so the data must cover all that has to survive in it. Data of
/// different sizes, a zero block size, or a page size that does not divide
/// the sector size fail with BadArgument.
[[nodiscard]] platform::PlatformResult<std::vector<PlannedOp>> planWrite(
    const PlanInput& input);

}  // namespace storage
