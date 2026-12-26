// uses-cert: stamp-file GOLD 9EFF-C9C5-0ED5-622D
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
// uses-cert: stamp GOLD 0F72-06F3-2CF3-4EB3
std::size_t countOf(core::Size<core::bytes> size) noexcept
{
    return static_cast<std::size_t>(size.value());
}

}  // namespace

// uses-cert: stamp GOLD EC18-067C-D12F-EB5A
void IdfSlotFlash::aim(const std::optional<recovery::RecoverySlot>& slot)
{
    aimed_ = slot;
}

// uses-cert: stamp GOLD 0320-88B2-4D85-0895
IdfSlotFlash::Result IdfSlotFlash::erase(recovery::SlotOffset at,
                                         recovery::EraseChunk chunk)
{
    const std::size_t length = countOf(chunk.length);
    const auto slot = changeable(at, length);
    if (!slot ||
        !parts_.flash.erase(*slot, countOf(at.fromStart), length)) {
        return kFailed;
    }
    return {};
}

// uses-cert: stamp GOLD A6D9-EC35-0BE3-A998
IdfSlotFlash::Result IdfSlotFlash::write(recovery::SlotOffset at,
                                         std::span<const std::byte> data)
{
    const auto slot = changeable(at, data.size());
    if (!slot ||
        !parts_.flash.write(*slot, countOf(at.fromStart), data)) {
        return kFailed;
    }
    return {};
}

// uses-cert: stamp GOLD 6082-B6B1-F723-947A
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
// uses-cert: stamp GOLD 0718-FFC6-CA3A-835B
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
// uses-cert: stamp GOLD 7D3E-2FB1-B52A-6CCE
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
// uses-cert: stamp GOLD BA11-4F51-E335-D626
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
// uses-cert: stamp GOLD 04C9-FA36-23EA-FB78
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

/// The reachable slot, to be changed: nothing until the rule named one.
// uses-cert: stamp GOLD 04C2-BCD5-86AE-A192
std::optional<AimedPartition> IdfSlotFlash::changeable(
    recovery::SlotOffset at, std::size_t length) const
{
    const auto slot = reach(at, length);
    if (!slot || !aimed_) {
        return std::nullopt;
    }
    return AimedPartition{*aimed_, *slot};
}

/// The block is on the heap: the task stack is for TLS.
// uses-cert: stamp GOLD 7B04-5180-4D70-89F0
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

// uses-cert: stamp GOLD 1B9B-F418-D9B0-0254
bool IdfSlotFlash::feedBlock(boot_shell::PartitionRef slot,
                             std::size_t offset,
                             std::span<std::uint8_t> block) const
{
    return parts_.ota.readPartition(slot, offset, block) ==
               boot_shell::kEspOk &&
           parts_.hash.add(std::as_bytes(block)).has_value();
}

}  // namespace recovery_shell
