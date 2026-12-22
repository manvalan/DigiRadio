// uses-cert: stamp-file GOLD 7EA2-2786-7834-993C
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
// uses-cert: stamp GOLD DE63-5369-82EA-ABE7
std::size_t positionOf(boot_shell::PartitionRef partition) noexcept
{
    return static_cast<std::size_t>(partition) - 1;
}

/// Bytes of a whole slot, as a container counts them.
// uses-cert: stamp GOLD B425-660E-B3A0-3B18
std::size_t slotBytes() noexcept
{
    return static_cast<std::size_t>(boot::kOtaSlotCapacityBytes.value());
}

}  // namespace

// uses-cert: stamp GOLD 198E-DA3D-85F3-79F4
boot_shell::PartitionRef FakeFlash::addPartition(
    std::uint8_t subtype, std::vector<std::uint8_t> bytes)
{
    partitions_.push_back(FakePartition{subtype, std::move(bytes), 0});
    return static_cast<boot_shell::PartitionRef>(partitions_.size());
}

// uses-cert: stamp GOLD EB18-683F-367C-AF0B
boot_shell::PartitionRef FakeFlash::find(std::uint8_t subtype) const
{
    for (std::size_t i = 0; i < partitions_.size(); ++i) {
        if (partitions_[i].subtype == subtype) {
            return static_cast<boot_shell::PartitionRef>(i + 1);
        }
    }
    return boot_shell::kNoPartitionRef;
}

// uses-cert: stamp GOLD 75C9-A5E1-9563-3120
const std::vector<std::uint8_t>& FakeFlash::bytesOf(
    boot_shell::PartitionRef partition) const
{
    return at(partition).bytes;
}

// uses-cert: stamp GOLD DB32-F1F3-E31B-A075
std::size_t FakeFlash::writtenTo(boot_shell::PartitionRef partition) const
{
    return at(partition).written;
}

// uses-cert: stamp GOLD 905D-02D8-1B58-6AAD
void FakeFlash::storeBlock(boot_shell::PartitionRef partition,
                           std::span<const std::uint8_t> block)
{
    FakePartition& target = mutableAt(partition);
    std::copy(block.begin(), block.end(),
              target.bytes.begin() + static_cast<std::ptrdiff_t>(
                                         target.written));
    target.written += block.size();
}

// uses-cert: stamp GOLD 6AE7-ADDF-C6E1-AF75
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

// uses-cert: stamp GOLD F6B1-5006-D339-DF96
const FakePartition& FakeFlash::at(boot_shell::PartitionRef partition) const
{
    return partitions_[positionOf(partition)];
}

// uses-cert: stamp GOLD B4D6-BAB5-28D3-1673
FakePartition& FakeFlash::mutableAt(boot_shell::PartitionRef partition)
{
    return partitions_[positionOf(partition)];
}

// uses-cert: stamp GOLD 3ABA-2523-5C14-878E
std::vector<std::uint8_t> blankImage()
{
    return std::vector<std::uint8_t>(slotBytes(), kBlankByte);
}

// uses-cert: stamp GOLD BCA2-334D-CEF2-E564
std::vector<std::uint8_t> productionImage()
{
    std::vector<std::uint8_t> image(slotBytes(), kFillByte);
    image[0] = kDescriptionByte;
    return image;
}

// uses-cert: stamp GOLD 6274-9796-55A7-CE4B
std::vector<std::uint8_t> safeMarkerBytes()
{
    std::vector<std::uint8_t> marker;
    for (const std::uint8_t encoded : boot::kSafeMarkerXor) {
        marker.push_back(encoded ^ boot::kSafeMarkerXorKey);
    }
    return marker;
}

// uses-cert: stamp GOLD F0C3-71B8-4656-D9A4
std::vector<std::uint8_t> imageWithMarkerAt(std::size_t offset)
{
    std::vector<std::uint8_t> image = productionImage();
    const std::vector<std::uint8_t> marker = safeMarkerBytes();
    std::copy(marker.begin(), marker.end(),
              image.begin() + static_cast<std::ptrdiff_t>(offset));
    return image;
}

// uses-cert: stamp GOLD 6810-BE67-FCAB-90E2
std::vector<std::uint8_t> safeImage()
{
    return imageWithMarkerAt(kMarkerMidOffset);
}

}  // namespace boot_shell_test
