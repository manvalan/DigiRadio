// uses-cert: stamp-file GOLD C00A-38F3-EE50-A6A4
/// @file
/// In-memory flash of the boot-shell tests: OTA partitions that hold bytes,
/// and the builders of the images the tests install in them.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "boot/partition_constants.hpp"
#include "boot/safe_marker_constants.hpp"
#include "boot_shell/esp_values.hpp"
#include "shell_test_constants.hpp"

namespace boot_shell_test {

/// One partition of the fake flash.
// uses-cert: stamp GOLD 4234-BDD5-FCE1-5A7C
struct FakePartition {
    /// Subtype the OTA lookup matches.
    std::uint8_t subtype;

    /// Every byte of the partition.
    std::vector<std::uint8_t> bytes;

    /// Bytes stored so far by OTA writes, in order.
    std::size_t written;
};

/// Partitions of the fake flash. A reference is the position plus one, so
/// that zero is left for "no partition".
// uses-cert: stamp GOLD B711-3B0C-65A8-F4F6
class FakeFlash {
public:
    /// Adds a partition with the given subtype and content.
    boot_shell::PartitionRef addPartition(std::uint8_t subtype,
                                          std::vector<std::uint8_t> bytes);

    /// Reference of the partition with the subtype, or no partition.
    [[nodiscard]] boot_shell::PartitionRef find(std::uint8_t subtype) const;

    /// Every byte of the partition.
    [[nodiscard]] const std::vector<std::uint8_t>& bytesOf(
        boot_shell::PartitionRef partition) const;

    /// Bytes stored by OTA writes into the partition so far.
    [[nodiscard]] std::size_t writtenTo(
        boot_shell::PartitionRef partition) const;

    /// Appends a block after the bytes already written to the partition.
    void storeBlock(boot_shell::PartitionRef partition,
                    std::span<const std::uint8_t> block);

    /// True when the range lies inside the partition.
    [[nodiscard]] bool readRange(boot_shell::PartitionRef partition,
                                 std::size_t offset,
                                 std::span<std::uint8_t> out) const;

private:
    [[nodiscard]] const FakePartition& at(
        boot_shell::PartitionRef partition) const;
    [[nodiscard]] FakePartition& mutableAt(
        boot_shell::PartitionRef partition);

    std::vector<FakePartition> partitions_;
};

/// A blank partition: every byte erased to 0xFF, no description.
std::vector<std::uint8_t> blankImage();

/// A production image: a description and no safe marker.
std::vector<std::uint8_t> productionImage();

/// The safe marker as an image stores it: the XOR-encoded constant, decoded.
std::vector<std::uint8_t> safeMarkerBytes();

/// A production image with the safe marker written at the given offset.
std::vector<std::uint8_t> imageWithMarkerAt(std::size_t offset);

/// A safe image: the marker lies well inside the scanned part.
std::vector<std::uint8_t> safeImage();

}  // namespace boot_shell_test
