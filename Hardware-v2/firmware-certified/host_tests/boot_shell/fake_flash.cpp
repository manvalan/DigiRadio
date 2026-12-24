// uses-cert: stamp-file GOLD 8ECE-AE12-E58D-1FD1
/// @file
/// Implementation of the in-memory flash of the boot-shell tests.
#include "fake_flash.hpp"

#include <cstddef>
#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

namespace boot_shell_test {

namespace {

/// Index of the partition a reference names: references start at one.
// uses-cert: stamp GOLD 5279-2AB6-FA8C-8135
std::size_t positionOf(boot_shell::PartitionRef partition) noexcept
{
    return static_cast<std::size_t>(partition) - 1;
}

/// Bytes of a whole slot, as a container counts them.
// uses-cert: stamp GOLD 7F9D-0392-28BE-0DEC
std::size_t slotBytes() noexcept
{
    return static_cast<std::size_t>(boot::kOtaSlotCapacityBytes.value());
}

}  // namespace

// uses-cert: stamp GOLD 6FF1-B250-9661-6770
boot_shell::PartitionRef FakeFlash::addPartition(
    std::uint8_t subtype, std::vector<std::uint8_t> bytes)
{
    partitions_.push_back(FakePartition{subtype, std::move(bytes), 0});
    return static_cast<boot_shell::PartitionRef>(partitions_.size());
}

// uses-cert: stamp GOLD 7483-91AD-54A3-EBFD
boot_shell::PartitionRef FakeFlash::find(std::uint8_t subtype) const
{
    for (std::size_t i = 0; i < partitions_.size(); ++i) {
        if (partitions_[i].subtype == subtype) {
            return static_cast<boot_shell::PartitionRef>(i + 1);
        }
    }
    return boot_shell::kNoPartitionRef;
}

// uses-cert: stamp GOLD 4FD5-9A5D-46F3-DBFB
const std::vector<std::uint8_t>& FakeFlash::bytesOf(
    boot_shell::PartitionRef partition) const
{
    return at(partition).bytes;
}

// uses-cert: stamp GOLD 8BB9-70CB-0C5D-6179
std::size_t FakeFlash::writtenTo(boot_shell::PartitionRef partition) const
{
    return at(partition).written;
}

// uses-cert: stamp GOLD B71B-9056-ED2F-7F48
void FakeFlash::storeBlock(boot_shell::PartitionRef partition,
                           std::span<const std::uint8_t> block)
{
    FakePartition& target = mutableAt(partition);
    std::copy(block.begin(), block.end(),
              target.bytes.begin() + static_cast<std::ptrdiff_t>(
                                         target.written));
    target.written += block.size();
}

// uses-cert: stamp GOLD F972-AFEA-5778-CDAE
bool FakeFlash::readRange(boot_shell::PartitionRef partition,
                          std::size_t offset,
                          std::span<std::uint8_t> out) const
{
    const std::vector<std::uint8_t>& bytes = at(partition).bytes;
    if (offset + out.size() > bytes.size()) {
        return false;
    }
    std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(offset),
                out.size(), out.begin());
    return true;
}

// uses-cert: stamp GOLD 52D4-F0E7-8AE5-3F0D
const FakePartition& FakeFlash::at(boot_shell::PartitionRef partition) const
{
    return partitions_[positionOf(partition)];
}

// uses-cert: stamp GOLD C14C-5AD7-AC7A-BB98
FakePartition& FakeFlash::mutableAt(boot_shell::PartitionRef partition)
{
    return partitions_[positionOf(partition)];
}

// uses-cert: stamp GOLD 546C-1357-DB66-8789
std::vector<std::uint8_t> blankImage()
{
    return std::vector<std::uint8_t>(slotBytes(), kBlankByte);
}

// uses-cert: stamp GOLD 129A-411C-16ED-93E2
std::vector<std::uint8_t> productionImage()
{
    std::vector<std::uint8_t> image(slotBytes(), kFillByte);
    image[0] = kDescriptionByte;
    return image;
}

// uses-cert: stamp GOLD 467B-FB3D-4ADB-B4E3
std::vector<std::uint8_t> safeMarkerBytes()
{
    std::vector<std::uint8_t> marker;
    for (const std::uint8_t encoded : boot::kSafeMarkerXor) {
        marker.push_back(encoded ^ boot::kSafeMarkerXorKey);
    }
    return marker;
}

// uses-cert: stamp GOLD F09B-DD71-E63B-8FC4
std::vector<std::uint8_t> imageWithMarkerAt(std::size_t offset)
{
    std::vector<std::uint8_t> image = productionImage();
    const std::vector<std::uint8_t> marker = safeMarkerBytes();
    std::copy(marker.begin(), marker.end(),
              image.begin() + static_cast<std::ptrdiff_t>(offset));
    return image;
}

// uses-cert: stamp GOLD F657-AF48-F11E-ABC8
std::vector<std::uint8_t> safeImage()
{
    return imageWithMarkerAt(kMarkerMidOffset);
}

}  // namespace boot_shell_test
