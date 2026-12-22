// uses-cert: stamp-file GOLD 6494-3742-489C-5F13
/// @file
/// Which erase and program operations turn the flash content into the
/// wanted one.
#include "storage/write_plan.hpp"

#include <algorithm>

#include "storage/write_plan_constants.hpp"

namespace storage {
namespace {

using Bytes = std::span<const std::uint8_t>;

/// The same address range as it is and as it must become.
// uses-cert: stamp GOLD 4289-7DDF-A3B4-1F98
struct Range {
    /// Bytes read.
    Bytes current;
    /// Bytes to leave.
    Bytes wanted;

    /// The part that starts at offset, cut at the end of the range.
    // uses-cert: stamp GOLD 55CD-8545-ECFC-1A74
    [[nodiscard]] Range part(std::size_t offset, std::size_t count) const
    {
        const std::size_t length = std::min(count, current.size() - offset);
        return {current.subspan(offset, length),
                wanted.subspan(offset, length)};
    }
};

/// One sector and where its pages are.
// uses-cert: stamp GOLD 38BF-6140-2394-07BC
struct Sector {
    /// Content of the sector, or of the part that holds data.
    Range bytes;
    /// Index of the sector.
    std::uint32_t number;
    /// Index of its first page.
    std::uint32_t firstPage;
    /// Size of a page.
    std::uint32_t pageBytes;
};

/// Whether a page has to be programmed.
using PageTest = bool (*)(const Range&);

/// Sizes that a plan can be made for.
// uses-cert: stamp GOLD AFFA-71E9-B801-E107
bool isUsable(const PlanInput& input)
{
    const Geometry& size = input.geometry;
    return input.current.size() == input.wanted.size() &&
           size.sectorBytes != 0 && size.pageBytes != 0 &&
           size.sectorBytes % size.pageBytes == 0;
}

/// Programming only clears bits, so a bit that must be set needs an erase.
// uses-cert: stamp GOLD 3DDB-4F98-B458-E216
bool needsErase(const Range& range)
{
    return !std::ranges::equal(
        range.current, range.wanted,
        [](std::uint8_t now, std::uint8_t next) {
            return (now & next) == next;
        });
}

/// Page test of a sector that keeps its content.
// uses-cert: stamp GOLD 0BA4-94F2-791B-55DA
bool differs(const Range& page)
{
    return !std::ranges::equal(page.current, page.wanted);
}

/// Page test of an erased sector, whatever it held before.
// uses-cert: stamp GOLD AB17-B081-16DA-ACD6
bool holdsData(const Range& page)
{
    return std::ranges::any_of(page.wanted, [](std::uint8_t byte) {
        return byte != kErasedByte;
    });
}

/// Adds a program operation for each page that the test selects.
// uses-cert: stamp GOLD EE80-4544-8EBF-F9E3
void appendPrograms(const Sector& sector, PageTest isNeeded,
                    std::vector<PlannedOp>& plan)
{
    const std::size_t size = sector.bytes.current.size();
    for (std::size_t at = 0; at < size; at += sector.pageBytes) {
        if (isNeeded(sector.bytes.part(at, sector.pageBytes))) {
            const auto page =
                static_cast<std::uint32_t>(at / sector.pageBytes);
            plan.push_back({FlashOp::ProgramPage, sector.firstPage + page});
        }
    }
}

/// Adds what one sector needs: nothing when it is already right.
// uses-cert: stamp GOLD CC53-E02A-E87B-18B8
void appendSector(const Sector& sector, std::vector<PlannedOp>& plan)
{
    if (!needsErase(sector.bytes)) {
        appendPrograms(sector, differs, plan);
        return;
    }
    plan.push_back({FlashOp::EraseSector, sector.number});
    appendPrograms(sector, holdsData, plan);
}

/// The sector that starts at offset.
// uses-cert: stamp GOLD 706A-8F91-7D04-5231
Sector sectorAt(const PlanInput& input, std::size_t offset)
{
    const Geometry& size = input.geometry;
    const Range all{input.current, input.wanted};
    return {all.part(offset, size.sectorBytes),
            static_cast<std::uint32_t>(offset / size.sectorBytes),
            static_cast<std::uint32_t>(offset / size.pageBytes),
            size.pageBytes};
}

}  // namespace

// uses-cert: stamp GOLD 94C0-BA4B-5010-C473
platform::PlatformResult<std::vector<PlannedOp>> planWrite(
    const PlanInput& input)
{
    if (!isUsable(input)) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    std::vector<PlannedOp> plan;
    const std::size_t step = input.geometry.sectorBytes;
    for (std::size_t at = 0; at < input.current.size(); at += step) {
        appendSector(sectorAt(input, at), plan);
    }
    return plan;
}

}  // namespace storage
