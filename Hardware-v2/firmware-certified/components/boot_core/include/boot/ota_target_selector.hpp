// uses-cert: stamp-file GOLD 522B-5A35-BECC-425F
/// @file
/// Choice of the OTA slot that receives a new firmware image.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/slot_info.hpp"

namespace boot {

/// Reasons why no slot can receive a new image.
enum class RefusalReason { NoSafeSlotReachable, NoWritableSlot, InvalidTable };

/// Decides which OTA slot a new image is written to.
///
/// The running slot is never written, and the safe image is never
/// overwritten, so that a failed update always leaves a way back.
// uses-cert: stamp GOLD B644-CA9B-8658-81E3
class OtaTargetSelector {
public:
    /// Returns the index of the slot to write, or the reason for refusing.
    [[nodiscard]] static std::expected<std::uint8_t, RefusalReason> select(
        const SlotInfo& slot0, const SlotInfo& slot1) noexcept;
};

}  // namespace boot
