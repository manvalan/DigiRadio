// uses-cert: stamp-file GOLD DC95-0EA0-5E23-0B76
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

// uses-cert: stamp GOLD CE16-EAE1-1D81-77DD
IdfOtaSink::IdfOtaSink(IEspOtaApi& ota, boot::ISlotTable& slots) noexcept
    : ota_(ota), slots_(slots), session_(0), phase_(Phase::Idle)
{
}

// uses-cert: stamp GOLD 073B-5515-EDFB-D968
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

// uses-cert: stamp GOLD 1C17-13C1-00BA-70F4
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

// uses-cert: stamp GOLD 1B6C-9AC5-816A-D3CB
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

// uses-cert: stamp GOLD A6EC-29AF-1F45-D20F
void IdfOtaSink::abort() noexcept
{
    if (phase_ == Phase::Writing) {
        ota_.abortWrite(session_);
    }
    phase_ = Phase::Idle;
}

// uses-cert: stamp GOLD 9BA2-0B53-1524-9C29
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

// uses-cert: stamp GOLD F4C6-3F07-1457-0B27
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

// uses-cert: stamp GOLD 7550-DD16-9C4F-C600
bool IdfOtaSink::isSizeAccepted(core::Size<core::bytes> size) noexcept
{
    return size > core::Size<core::bytes>{0} &&
           size <= boot::kOtaSlotCapacityBytes;
}

}  // namespace boot_shell
