// uses-cert: stamp-file GOLD 898F-AF4D-3E52-7151
/// @file
/// Fakes of the seams of recovery_shell.
#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "../recovery_core/image_fixtures.hpp"
#include "recovery_shell/esp_hash_api.hpp"
#include "recovery_shell/esp_heap_api.hpp"
#include "recovery_shell/esp_recovery_flash_api.hpp"

namespace recovery_shell_test {

/// One change asked of the flash.
// uses-cert: stamp GOLD DF50-99C1-1977-0D88
struct FlashChange {
    /// The partition.
    boot_shell::PartitionRef partition;
    /// Where.
    std::size_t offset;
    /// How many bytes.
    std::size_t length;

    /// Same change.
    bool operator==(const FlashChange&) const = default;
};

/// Records erases and writes; one failure fails every call.
// uses-cert: stamp GOLD 407E-0791-11DD-E53A
class FakeRecoveryFlash final
    : public recovery_shell::IEspRecoveryFlashApi {
public:
    /// The erases asked.
    std::vector<FlashChange> erased;
    /// The writes asked.
    std::vector<FlashChange> written;
    /// The digest of the image, or nothing to fail.
    std::optional<recovery_shell::DigestBytes> appended{
        recovery_shell::DigestBytes{}};
    /// True when erases and writes fail.
    bool broken = false;
    /// The slot each change was asked for.
    std::vector<core::SlotIndex> named;

    /// Records the erase.
    // uses-cert: stamp GOLD 2107-B829-3F65-BCB5
    boot_shell::EspResult<void> erase(
        const recovery_shell::AimedPartition& aimed, std::size_t offset,
        std::size_t length) override
    {
        named.push_back(aimed.slot.index());
        erased.push_back({aimed.partition, offset, length});
        return outcome();
    }

    /// Records the write.
    // uses-cert: stamp GOLD 8CC5-3DD8-4AC2-E474
    boot_shell::EspResult<void> write(
        const recovery_shell::AimedPartition& aimed, std::size_t offset,
        std::span<const std::byte> data) override
    {
        named.push_back(aimed.slot.index());
        written.push_back({aimed.partition, offset, data.size()});
        return outcome();
    }

    /// The scripted digest.
    // uses-cert: stamp GOLD BAD9-76CC-323B-4E88
    boot_shell::EspResult<recovery_shell::DigestBytes> imageDigest(
        boot_shell::PartitionRef) const override
    {
        if (!appended) {
            return std::unexpected(boot_shell::kEspFail);
        }
        return *appended;
    }

private:
    // uses-cert: stamp GOLD 9B18-EB51-D64B-4AB3
    boot_shell::EspResult<void> outcome() const
    {
        if (broken) {
            return std::unexpected(boot_shell::kEspFail);
        }
        return {};
    }
};

/// Keeps the bytes added and answers their fake digest.
// uses-cert: stamp GOLD 3B14-B771-8595-A60F
class FakeHash final : public recovery_shell::IEspHashApi {
public:
    /// The bytes added since begin().
    recovery_test::Bytes added;
    /// True when finish() fails.
    bool broken = false;

    /// Forgets the bytes.
    // uses-cert: stamp GOLD F56E-9725-8068-8342
    boot_shell::EspResult<void> begin() override
    {
        added.clear();
        return {};
    }

    /// Keeps the bytes.
    // uses-cert: stamp GOLD 144F-96E0-5216-E8FD
    boot_shell::EspResult<void> add(
        std::span<const std::byte> data) override
    {
        added.insert(added.end(), data.begin(), data.end());
        return {};
    }

    /// The fake digest of the bytes.
    // uses-cert: stamp GOLD 19A0-28B2-63D2-AA4F
    boot_shell::EspResult<recovery_shell::DigestBytes> finish() override
    {
        if (broken) {
            return std::unexpected(boot_shell::kEspFail);
        }
        recovery_shell::DigestBytes digest{};
        std::ranges::copy(recovery_test::fakeDigest(added).bytes(),
                          digest.begin());
        return digest;
    }
};

/// The blocks not given back.
// uses-cert: stamp GOLD 388F-1E83-0195-3BE8
struct HeapCount {
    /// One block handed out.
    // uses-cert: stamp GOLD EB35-6F79-84CB-BF3C
    void noteTaken() { ++live; }

    /// One block given back.
    // uses-cert: stamp GOLD E491-775B-516F-B22D
    void noteGiven() { --live; }

    /// Blocks out.
    int live = 0;
};

/// Blocks from the host heap, counted.
// uses-cert: stamp GOLD 71B0-3D0D-B688-EE59
class FakeHeap final : public recovery_shell::IEspHeapApi {
public:
    /// The blocks out.
    HeapCount blocks;
    /// True when there is no room.
    bool full = false;

    /// A block, unless full.
    // uses-cert: stamp GOLD 4D0D-6812-BD5A-8491
    std::byte* allocate(std::size_t bytes) override
    {
        if (full) {
            return nullptr;
        }
        blocks.noteTaken();
        return new std::byte[bytes];
    }

    /// Frees the block.
    // uses-cert: stamp GOLD 3326-AF0A-C0B2-58DB
    void release(std::byte* block) noexcept override
    {
        blocks.noteGiven();
        delete[] block;
    }
};

}  // namespace recovery_shell_test
