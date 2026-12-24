// uses-cert: stamp-file GOLD A962-5151-67E2-637D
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

// uses-cert: stamp GOLD 4173-EF3B-3B9A-1156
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

// uses-cert: stamp GOLD D21A-F8EC-A417-799C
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

// uses-cert: stamp GOLD 8485-BD16-3380-701D
IdfSlotFlash::Result IdfSlotFlash::read(recovery::SlotOffset at,
                                        std::span<std::byte> into) const
{
    const auto slot = reach(at, into.size());
    const std::span<std::uint8_t> raw{
        reinterpret_cast<std::uint8_t*>(into.data()), into.size()};
    if (!slot || parts_.ota.readPartition(*slot, countOf(at.fromStart), raw) !=
                     boot_shell::kEspOk) {
        return kFailed;
    }
    return {};
}

std::expected<core::Sha256Digest, recovery::SlotFlashError>
// uses-cert: stamp GOLD B51C-90D6-F4FD-3EC4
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
// uses-cert: stamp GOLD 5FC5-459C-DDA5-5518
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
// uses-cert: stamp GOLD E647-EA1B-E89A-0ED8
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
// uses-cert: stamp GOLD 86A5-8846-243B-B1B8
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
// uses-cert: stamp GOLD 95D8-B8FB-2CD5-69FE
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

// uses-cert: stamp GOLD 80AA-F9C5-F248-1269
bool IdfSlotFlash::feedBlock(boot_shell::PartitionRef slot,
                             std::size_t offset,
                             std::span<std::uint8_t> block) const
{
    return parts_.ota.readPartition(slot, offset, block) ==
               boot_shell::kEspOk &&
           parts_.hash.add(std::as_bytes(block)).has_value();
}

}  // namespace recovery_shell
