// uses-cert: stamp-file GOLD C801-21EF-01FA-007E
/// @file
/// Destination of a firmware image: one OTA slot, written through the OTA
/// seam after a second check of the slot.

#include "boot_shell/idf_ota_sink.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/partition_constants.hpp"
#include "boot/slot_info.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/ota_subtypes.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD C554-3878-EE27-9ACA
IdfOtaSink::IdfOtaSink(IEspOtaApi& ota, boot::ISlotTable& slots) noexcept
    : ota_(ota), slots_(slots), session_(0), phase_(Phase::Idle)
{
}

// uses-cert: stamp GOLD 6554-4E4B-A75B-932A
std::expected<void, boot::SinkError> IdfOtaSink::begin(
    boot::SlotNumber slot, core::Size<core::bytes> size)
{
    if (phase_ != Phase::Idle || !isSizeAccepted(size)) {
        return std::unexpected(boot::SinkError::Rejected);
    }
    const auto target = checkedTarget(slot.value());
    if (!target) {
        return std::unexpected(target.error());
    }
    const auto began = ota_.beginSequentialWrite(*target);
    if (!began) {
        return std::unexpected(boot::SinkError::StorageFailed);
    }
    session_ = *began;
    phase_ = Phase::Writing;
    return {};
}

// uses-cert: stamp GOLD 2D00-BF42-5BD6-9008
std::expected<void, boot::SinkError> IdfOtaSink::write(
    std::span<const std::uint8_t> block)
{
    if (phase_ != Phase::Writing) {
        return std::unexpected(boot::SinkError::Rejected);
    }
    if (!ota_.writeBlock(session_, block)) {
        return std::unexpected(boot::SinkError::StorageFailed);
    }
    return {};
}

// uses-cert: stamp GOLD C6CF-BBA9-F6F7-81F1
std::expected<void, boot::SinkError> IdfOtaSink::finish()
{
    if (phase_ != Phase::Writing) {
        return std::unexpected(boot::SinkError::Rejected);
    }
    const EspResult<void> ended = ota_.endWrite(session_);
    phase_ = Phase::Idle;
    if (!ended) {
        return std::unexpected(boot::SinkError::StorageFailed);
    }
    return {};
}

// uses-cert: stamp GOLD C38A-84FC-06EE-BEE4
void IdfOtaSink::abort() noexcept
{
    if (phase_ == Phase::Writing) {
        ota_.abortWrite(session_);
    }
    phase_ = Phase::Idle;
}

// uses-cert: stamp GOLD DFA1-6AC7-C134-BAFB
std::expected<PartitionRef, boot::SinkError> IdfOtaSink::checkedTarget(
    std::uint8_t slot)
{
    if (!isWritableSlot(slot)) {
        return std::unexpected(boot::SinkError::Rejected);
    }
    const PartitionRef partition =
        ota_.findOtaPartition(subtypeOfSlot(slot));
    if (partition == kNoPartitionRef) {
        return std::unexpected(boot::SinkError::Rejected);
    }
    return partition;
}

// uses-cert: stamp GOLD 12F4-0143-66CE-94FA
bool IdfOtaSink::isWritableSlot(std::uint8_t slot)
{
    if (slot >= boot::kOtaSlotCount) {
        return false;
    }
    const auto described = slots_.describe(boot::SlotNumber{slot});
    if (!described) {
        return false;
    }
    return described->content() != boot::SlotContent::Safe &&
           !described->isRunning();
}

// uses-cert: stamp GOLD E201-B717-0033-97C8
bool IdfOtaSink::isSizeAccepted(core::Size<core::bytes> size) noexcept
{
    return size > core::Size<core::bytes>{0} &&
           size <= boot::kOtaSlotCapacityBytes;
}

}  // namespace boot_shell
