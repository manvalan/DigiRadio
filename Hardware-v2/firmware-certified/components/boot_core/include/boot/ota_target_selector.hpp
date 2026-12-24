// uses-cert: stamp-file GOLD 3E0D-5326-9A7A-022D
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
// uses-cert: stamp GOLD 7477-3F5A-BA41-F81E
class OtaTargetSelector {
public:
    /// Returns the index of the slot to write, or the reason for refusing.
    [[nodiscard]] static std::expected<core::SlotIndex, RefusalReason> select(
        const SlotInfo& slot0, const SlotInfo& slot1) noexcept;
};

}  // namespace boot
