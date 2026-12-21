// uses-cert: stamp-file GOLD 85BA-4B67-49AD-0824
/// @file
/// Reset cause and abnormal-reset counter kept across resets, from the chip
/// reset code and the NVS namespace of the boot guard.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/reset_history.hpp"
#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/esp_reset_api.hpp"

namespace boot_shell {

/// Reads the reset cause from the chip and stores the abnormal-reset counter
/// in the boot guard's NVS namespace. The safe Wi-Fi namespace is never
/// opened and nothing is ever erased.
// uses-cert: stamp GOLD FF72-D0B4-3916-74EB
class NvsResetHistory final : public boot::IResetHistory {
public:
    /// Reads through the reset and NVS seams, which must outlive the history.
    NvsResetHistory(IEspResetApi& reset, IEspNvsApi& nvs) noexcept;

    /// Cause of the reset that started the current boot.
    [[nodiscard]] boot::ResetKind lastReset() const noexcept override;

    /// Abnormal resets in a row, as last stored. A missing or unreadable
    /// counter reads as zero.
    [[nodiscard]] std::uint8_t abnormalCount() const noexcept override;

    /// Stores the abnormal-reset counter.
    [[nodiscard]] std::expected<void, boot::HistoryError> storeAbnormalCount(
        std::uint8_t count) noexcept override;

private:
    [[nodiscard]] EspResult<void> writeCount(NvsSessionId session,
                                             std::uint8_t count) noexcept;

    IEspResetApi& reset_;
    IEspNvsApi& nvs_;
};

}  // namespace boot_shell
