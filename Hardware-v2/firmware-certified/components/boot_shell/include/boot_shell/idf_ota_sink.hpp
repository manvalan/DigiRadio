// uses-cert: stamp-file GOLD CE6B-958D-C1A7-3084
/// @file
/// Destination of a firmware image: one OTA slot, written through the OTA
/// seam after a second check of the slot.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "boot/ota_sink.hpp"
#include "boot/slot_table.hpp"
#include "boot_shell/esp_ota_api.hpp"

namespace boot_shell {

/// Writes a new image into a non-running production slot. Before the write
/// starts it reads the slot again and refuses the safe slot and the running
/// one, even when the selector already chose another slot.
// uses-cert: stamp GOLD 2498-5B73-7B01-EAEE
class IdfOtaSink final : public boot::IOtaSink {
public:
    /// Writes through the given OTA seam and checks the slots through the
    /// given table; both must outlive the sink.
    IdfOtaSink(IEspOtaApi& ota, boot::ISlotTable& slots) noexcept;

    /// Starts the write of an image of the given size into the slot.
    [[nodiscard]] std::expected<void, boot::SinkError> begin(
        boot::SlotNumber slot, core::Size<core::bytes> size) override;

    /// Stores the next block of the image.
    [[nodiscard]] std::expected<void, boot::SinkError> write(
        std::span<const std::uint8_t> block) override;

    /// Completes the image once every declared byte has been stored.
    [[nodiscard]] std::expected<void, boot::SinkError> finish() override;

    /// Gives up the image: the slot must not be booted from this point.
    void abort() noexcept override;

private:
    /// Where the sink stands between two of its calls.
    enum class Phase : std::uint8_t { Idle, Writing };

    [[nodiscard]] std::expected<PartitionRef, boot::SinkError> checkedTarget(
        std::uint8_t slot);
    [[nodiscard]] bool isWritableSlot(std::uint8_t slot);
    [[nodiscard]] static bool isSizeAccepted(
        core::Size<core::bytes> size) noexcept;

    IEspOtaApi& ota_;
    boot::ISlotTable& slots_;
    OtaSessionId session_;
    Phase phase_;
};

}  // namespace boot_shell
