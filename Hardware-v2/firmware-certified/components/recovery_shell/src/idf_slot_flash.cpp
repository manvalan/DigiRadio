// uses-cert: stamp-file GOLD 9F63-B483-7D7D-314E
/// @file
/// The operations on the slot that is not running.

#include "recovery_shell/idf_slot_flash.hpp"

#include <algorithm>

#include "boot/partition_constants.hpp"
#include "boot_shell/ota_subtypes.hpp"
#include "recovery_shell/recovery_shell_constants.hpp"

namespace recovery_shell {

namespace {

constexpr auto kFailed =
    std::unexpected(recovery::SlotFlashError::Failed);

/// Bytes of a size.
// uses-cert: stamp GOLD A64A-1B9B-5BF1-AA7A
std::size_t countOf(core::Size<core::bytes> size) noexcept
{
    return static_cast<std::size_t>(size.value());
}

}  // namespace

// uses-cert: stamp GOLD 62E3-FB3F-FF30-D13C
IdfSlotFlash::Result IdfSlotFlash::erase(recovery::SlotOffset at,
                                         recovery::EraseChunk chunk)
{
    const std::size_t length = countOf(chunk.length);
    const auto slot = reach(at, length);
    if (!slot ||
        !parts_.flash.erase(*slot, countOf(at.fromStart), length)) {
        return kFailed;
    }
    return {};
}

// uses-cert: stamp GOLD C7CB-B2AD-CB1B-75B2
IdfSlotFlash::Result IdfSlotFlash::write(recovery::SlotOffset at,
                                         std::span<const std::byte> data)
{
    const auto slot = reach(at, data.size());
    if (!slot ||
        !parts_.flash.write(*slot, countOf(at.fromStart), data)) {
        return kFailed;
    }
    return {};
}

std::expected<core::Sha256Digest, recovery::SlotFlashError>
// uses-cert: stamp GOLD F30D-C847-7AC6-2B3B
IdfSlotFlash::fileDigest(recovery::ImageSize length) const
{
    const auto slot = other();
    if (!slot || !parts_.hash.begin() ||
        !feed(*slot, countOf(length.value()))) {
        return kFailed;
    }
    const auto digest = parts_.hash.finish();
    if (!digest) {
        return kFailed;
    }
    return core::Sha256Digest{*digest};
}

std::expected<core::Sha256Digest, recovery::SlotFlashError>
// uses-cert: stamp GOLD CA9A-4153-49FF-0FD7
IdfSlotFlash::imageDigest() const
{
    const auto slot = other();
    if (!slot) {
        return kFailed;
    }
    const auto digest = parts_.flash.imageDigest(*slot);
    if (!digest) {
        return kFailed;
    }
    return core::Sha256Digest{*digest};
}

/// Nothing unless the running partition is one of the two OTA slots.
// uses-cert: stamp GOLD 0640-FDB3-96E6-B0DF
std::optional<boot_shell::PartitionRef> IdfSlotFlash::other() const
{
    const std::uint8_t running = parts_.ota.runningSubtype();
    const std::uint8_t first = boot_shell::subtypeOfSlot(0);
    const std::uint8_t second = boot_shell::subtypeOfSlot(1);
    if (running != first && running != second) {
        return std::nullopt;
    }
    const auto found =
        parts_.ota.findOtaPartition(running == first ? second : first);
    if (found == boot_shell::kNoPartitionRef) {
        return std::nullopt;
    }
    return found;
}

/// The other slot, if the range stays inside it.
// uses-cert: stamp GOLD 01E8-4700-F5ED-D2AC
std::optional<boot_shell::PartitionRef> IdfSlotFlash::reach(
    recovery::SlotOffset at, std::size_t length) const
{
    const std::size_t capacity = countOf(boot::kOtaSlotCapacityBytes);
    const std::size_t offset = countOf(at.fromStart);
    if (offset > capacity || length > capacity - offset) {
        return std::nullopt;
    }
    return other();
}

/// The block is on the heap: the task stack is for TLS.
// uses-cert: stamp GOLD C8DA-3879-A286-2B3C
bool IdfSlotFlash::feed(boot_shell::PartitionRef slot,
                        std::size_t length) const
{
    std::vector<std::uint8_t> block(kDigestBlockBytes);
    std::size_t done = 0;
    while (done < length) {
        const std::size_t count = std::min(block.size(), length - done);
        if (!feedBlock(slot, done, std::span(block).first(count))) {
            return false;
        }
        done += count;
    }
    return true;
}

// uses-cert: stamp GOLD 8C0D-8919-4858-FF03
bool IdfSlotFlash::feedBlock(boot_shell::PartitionRef slot,
                             std::size_t offset,
                             std::span<std::uint8_t> block) const
{
    return parts_.ota.readPartition(slot, offset, block) ==
               boot_shell::kEspOk &&
           parts_.hash.add(std::as_bytes(block)).has_value();
}

}  // namespace recovery_shell
