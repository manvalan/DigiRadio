// uses-cert: stamp-file GOLD D303-425A-6C85-D1A0
/// @file
/// Reset cause and abnormal-reset counter, from the chip reset code and the
/// boot guard's NVS namespace.

#include "boot_shell/nvs_reset_history.hpp"

#include <cstdint>
#include <expected>

#include "boot/reset_reason.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/reset_cause.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 2E7D-D0C3-ADB7-2F96
NvsResetHistory::NvsResetHistory(IEspResetApi& reset,
                                 IEspNvsApi& nvs) noexcept
    : reset_(reset), nvs_(nvs)
{
}

// uses-cert: stamp GOLD 177E-FFF6-62F2-55F6
boot::ResetKind NvsResetHistory::lastReset() const noexcept
{
    return boot::mapResetReason(rawResetFromChip(reset_.resetCauseCode()));
}

// uses-cert: stamp GOLD BBCB-1573-9F1D-7AC1
std::uint8_t NvsResetHistory::abnormalCount() const noexcept
{
    const auto opened = nvs_.open(kBootGuardNamespace, NvsAccess::ReadOnly);
    if (!opened) {
        return kNoStoredCount;
    }
    const auto stored = nvs_.getU8(*opened, kAbnormalCountKey);
    nvs_.close(*opened);
    return stored ? *stored : kNoStoredCount;
}

// uses-cert: stamp GOLD 64C4-6579-1CA0-BE06
std::expected<void, boot::HistoryError> NvsResetHistory::storeAbnormalCount(
    std::uint8_t count) noexcept
{
    const auto opened = nvs_.open(kBootGuardNamespace, NvsAccess::ReadWrite);
    if (!opened) {
        return std::unexpected(boot::HistoryError::WriteFailed);
    }
    const EspResult<void> written = writeCount(*opened, count);
    nvs_.close(*opened);
    if (!written) {
        return std::unexpected(boot::HistoryError::WriteFailed);
    }
    return {};
}

// uses-cert: stamp GOLD FDD4-9618-2CF5-6CF3
EspResult<void> NvsResetHistory::writeCount(NvsSessionId session,
                                           std::uint8_t count) noexcept
{
    const EspResult<void> set = nvs_.setU8(session, kAbnormalCountKey, count);
    if (!set) {
        return set;
    }
    return nvs_.commit(session);
}

}  // namespace boot_shell
