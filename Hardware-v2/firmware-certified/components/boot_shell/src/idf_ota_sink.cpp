// uses-cert: stamp-file GOLD DBA1-8585-A1C4-E75C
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

// uses-cert: stamp GOLD 97BF-52B3-2FED-A3A9
IdfOtaSink::IdfOtaSink(IEspOtaApi& ota, boot::ISlotTable& slots) noexcept
    : ota_(ota), slots_(slots), session_(0), phase_(Phase::Idle)
{
}

// uses-cert: stamp GOLD 3A4C-A817-6305-4E3D
std::expected<void, boot::SinkError> IdfOtaSink::begin(std::uint8_t slot,
                                                       std::size_t size)
{
    if (phase_ != Phase::Idle || !isSizeAccepted(size)) {
        return std::unexpected(boot::SinkError::Rejected);
    }
    const auto target = checkedTarget(slot);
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

// uses-cert: stamp GOLD 8A72-0D35-1057-785D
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

// uses-cert: stamp GOLD BCAD-C643-2BD4-1EA2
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

// uses-cert: stamp GOLD BE6B-3BCC-86F1-ECB0
void IdfOtaSink::abort() noexcept
{
    if (phase_ == Phase::Writing) {
        ota_.abortWrite(session_);
    }
    phase_ = Phase::Idle;
}

// uses-cert: stamp GOLD 8DC5-9F26-BE91-9B9C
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

// uses-cert: stamp GOLD B192-EEDA-D463-2E50
bool IdfOtaSink::isWritableSlot(std::uint8_t slot)
{
    if (slot >= boot::kOtaSlotCount) {
        return false;
    }
    const auto described = slots_.describe(slot);
    if (!described) {
        return false;
    }
    return described->content() != boot::SlotContent::Safe &&
           !described->isRunning();
}

// uses-cert: stamp GOLD BD40-E5B0-9FC2-0936
bool IdfOtaSink::isSizeAccepted(std::size_t size) noexcept
{
    return size > 0 && size <= boot::kOtaSlotCapacityBytes;
}

}  // namespace boot_shell
