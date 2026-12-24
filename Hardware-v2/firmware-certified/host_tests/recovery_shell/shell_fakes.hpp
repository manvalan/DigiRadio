// uses-cert: stamp-file GOLD 6228-A64D-CB91-3268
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
// uses-cert: stamp GOLD AF97-23B6-3A7B-59EB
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
// uses-cert: stamp GOLD F1D8-0A20-3FA2-BEF6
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
    // uses-cert: stamp GOLD 2178-9819-8486-7D58
    boot_shell::EspResult<void> erase(
        const recovery_shell::AimedPartition& aimed, std::size_t offset,
        std::size_t length) override
    {
        named.push_back(aimed.slot.index());
        erased.push_back({aimed.partition, offset, length});
        return outcome();
    }

    /// Records the write.
    // uses-cert: stamp GOLD F700-7D6A-E724-1C8D
    boot_shell::EspResult<void> write(
        const recovery_shell::AimedPartition& aimed, std::size_t offset,
        std::span<const std::byte> data) override
    {
        named.push_back(aimed.slot.index());
        written.push_back({aimed.partition, offset, data.size()});
        return outcome();
    }

    /// The scripted digest.
    // uses-cert: stamp GOLD BD3F-715C-75E4-0B3E
    boot_shell::EspResult<recovery_shell::DigestBytes> imageDigest(
        boot_shell::PartitionRef) const override
    {
        if (!appended) {
            return std::unexpected(boot_shell::kEspFail);
        }
        return *appended;
    }

private:
    // uses-cert: stamp GOLD B573-6594-64AA-B590
    boot_shell::EspResult<void> outcome() const
    {
        if (broken) {
            return std::unexpected(boot_shell::kEspFail);
        }
        return {};
    }
};

/// Keeps the bytes added and answers their fake digest.
// uses-cert: stamp GOLD 2ECE-BC07-CF9D-4059
class FakeHash final : public recovery_shell::IEspHashApi {
public:
    /// The bytes added since begin().
    recovery_test::Bytes added;
    /// True when finish() fails.
    bool broken = false;

    /// Forgets the bytes.
    // uses-cert: stamp GOLD 4BA8-5F60-2EEB-3580
    boot_shell::EspResult<void> begin() override
    {
        added.clear();
        return {};
    }

    /// Keeps the bytes.
    // uses-cert: stamp GOLD D76F-6BAC-0B60-FAEC
    boot_shell::EspResult<void> add(
        std::span<const std::byte> data) override
    {
        added.insert(added.end(), data.begin(), data.end());
        return {};
    }

    /// The fake digest of the bytes.
    // uses-cert: stamp GOLD D320-5797-8DCF-D40F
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
// uses-cert: stamp GOLD 698C-0569-73FC-2B71
struct HeapCount {
    /// One block handed out.
    // uses-cert: stamp GOLD A977-F444-4B6D-3352
    void noteTaken() { ++live; }

    /// One block given back.
    // uses-cert: stamp GOLD 0D7C-A9FA-9864-D941
    void noteGiven() { --live; }

    /// Blocks out.
    int live = 0;
};

/// Blocks from the host heap, counted.
// uses-cert: stamp GOLD A706-BB35-C1F2-DC84
class FakeHeap final : public recovery_shell::IEspHeapApi {
public:
    /// The blocks out.
    HeapCount blocks;
    /// True when there is no room.
    bool full = false;

    /// A block, unless full.
    // uses-cert: stamp GOLD 9485-E0BA-68BC-BF3F
    std::byte* allocate(std::size_t bytes) override
    {
        if (full) {
            return nullptr;
        }
        blocks.noteTaken();
        return new std::byte[bytes];
    }

    /// Frees the block.
    // uses-cert: stamp GOLD CADA-7771-FABF-BB54
    void release(std::byte* block) noexcept override
    {
        blocks.noteGiven();
        delete[] block;
    }
};

}  // namespace recovery_shell_test
