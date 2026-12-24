// uses-cert: stamp-file GOLD ECAD-BC44-8A25-A2C6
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
// uses-cert: stamp GOLD D322-3CB0-E33D-6B4E
struct Range {
    /// Bytes read.
    Bytes current;
    /// Bytes to leave.
    Bytes wanted;

    /// The part that starts at offset, cut at the end of the range.
    // uses-cert: stamp GOLD 0564-461E-1D5C-D26C
    [[nodiscard]] Range part(std::size_t offset, std::size_t count) const
    {
        const std::size_t length = std::min(count, current.size() - offset);
        return {current.subspan(offset, length),
                wanted.subspan(offset, length)};
    }
};

/// One sector and where its pages are.
// uses-cert: stamp GOLD 38AA-7E65-7341-6BD4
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
// uses-cert: stamp GOLD B19E-1B60-240E-2987
bool isUsable(const PlanInput& input)
{
    const Geometry& size = input.geometry;
    return input.current.size() == input.wanted.size() &&
           size.sectorBytes != 0 && size.pageBytes != 0 &&
           size.sectorBytes % size.pageBytes == 0;
}

/// Programming only clears bits, so a bit that must be set needs an erase.
// uses-cert: stamp GOLD 5474-BCDE-F4FE-DA2F
bool needsErase(const Range& range)
{
    return !std::ranges::equal(
        range.current, range.wanted,
        [](std::uint8_t now, std::uint8_t next) {
            return (now & next) == next;
        });
}

/// Page test of a sector that keeps its content.
// uses-cert: stamp GOLD 96D2-EC6A-F754-514B
bool differs(const Range& page)
{
    return !std::ranges::equal(page.current, page.wanted);
}

/// Page test of an erased sector, whatever it held before.
// uses-cert: stamp GOLD 1A72-51AD-3979-F013
bool holdsData(const Range& page)
{
    return std::ranges::any_of(page.wanted, [](std::uint8_t byte) {
        return byte != kErasedByte;
    });
}

/// Adds a program operation for each page that the test selects.
// uses-cert: stamp GOLD 3CA5-D371-4992-23F4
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
// uses-cert: stamp GOLD DEAC-D3F9-7A2D-A68D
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
// uses-cert: stamp GOLD 3268-8795-ED33-E077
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

// uses-cert: stamp GOLD 5D72-8C3E-2A8D-07ED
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
