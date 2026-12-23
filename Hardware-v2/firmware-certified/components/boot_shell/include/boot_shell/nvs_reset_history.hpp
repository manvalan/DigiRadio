// uses-cert: stamp-file GOLD 9901-C624-3E1D-0F92
/// @file
/// Reset cause and abnormal-reset counter kept across resets, from the chip
/// reset code and the NVS namespace of the boot guard.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/brownout_tally.hpp"
#include "boot/reset_history.hpp"
#include "boot_shell/esp_app_api.hpp"
#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/esp_reset_api.hpp"

namespace boot_shell {

/// Reads the reset cause from the chip and stores the abnormal-reset counter
/// in the boot guard's NVS namespace, with the digest of the image the
/// counter belongs to. A counter of another image, or one stored without a
/// digest, reads as zero. The safe Wi-Fi namespace is never opened and
/// nothing is ever erased. The brownout counter is kept in the same
/// namespace and is bound to no image.
// uses-cert: stamp GOLD 1C59-4C4B-A170-1832
class NvsResetHistory final : public boot::IResetHistory,
                              public boot::IBrownoutLog {
public:
    /// Reads through the reset, NVS and app seams, which must outlive the
    /// history.
    NvsResetHistory(IEspResetApi& reset, IEspNvsApi& nvs,
                    const IEspAppApi& app) noexcept;

    /// Cause of the reset that started the current boot.
    [[nodiscard]] boot::ResetKind lastReset() const noexcept override;

    /// Abnormal resets in a row of the running image, as last stored. A
    /// namespace or key that is missing, and a counter of another image,
    /// read as zero; any other failure is a read failure.
    [[nodiscard]] std::expected<std::uint8_t, boot::HistoryError>
    abnormalCount() const noexcept override;

    /// Stores the abnormal-reset counter as the running image's.
    [[nodiscard]] std::expected<void, boot::HistoryError> storeAbnormalCount(
        std::uint8_t count) noexcept override;

    /// Brownouts stored on this board. A namespace or key that is missing
    /// reads as zero; any other failure is a read failure.
    [[nodiscard]] std::expected<std::uint8_t, boot::HistoryError>
    brownoutCount() const noexcept override;

    /// Stores the brownout counter.
    [[nodiscard]] std::expected<void, boot::HistoryError> storeBrownoutCount(
        std::uint8_t count) noexcept override;

private:
    /// The stored counter, or zero when it is of another image.
    [[nodiscard]] EspResult<std::uint8_t> readCount(
        NvsSessionId session) const noexcept;

    /// True when the stored digest is the one of the running image. No
    /// digest, or one of the wrong length, is another image.
    [[nodiscard]] EspResult<bool> isOfRunningImage(
        NvsSessionId session) const noexcept;

    /// Stores the digest of the running image, unless it is stored already.
    [[nodiscard]] EspResult<void> bindRunningImage(
        NvsSessionId session) noexcept;

    [[nodiscard]] EspResult<void> writeCount(NvsSessionId session,
                                             std::uint8_t count) noexcept;

    IEspResetApi& reset_;
    IEspNvsApi& nvs_;
    const IEspAppApi& app_;
};

}  // namespace boot_shell
