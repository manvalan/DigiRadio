// uses-cert: stamp-file GOLD 5148-16F1-503E-7E0B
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

namespace {

/// A namespace or key that was never written means nothing is stored yet.
/// Any other code means the storage could not be read.
// uses-cert: stamp GOLD 8824-A97A-8015-866E
std::expected<std::uint8_t, boot::HistoryError> countOrFailure(
    EspCode code) noexcept
{
    if (code == kEspErrNotFound) {
        return kNoStoredCount;
    }
    return std::unexpected(boot::HistoryError::ReadFailed);
}

}  // namespace

// uses-cert: stamp GOLD C520-A70F-824A-58B3
NvsResetHistory::NvsResetHistory(IEspResetApi& reset,
                                 IEspNvsApi& nvs) noexcept
    : reset_(reset), nvs_(nvs)
{
}

// uses-cert: stamp GOLD ABC8-8DA2-BD85-D736
boot::ResetKind NvsResetHistory::lastReset() const noexcept
{
    return boot::mapResetReason(rawResetFromChip(reset_.resetCauseCode()));
}

// uses-cert: stamp GOLD 0BB5-FBEA-37F3-57D1
std::expected<std::uint8_t, boot::HistoryError> NvsResetHistory::abnormalCount()
    const noexcept
{
    const EspResult<NvsSessionId> opened =
        nvs_.open(kBootGuardNamespace, NvsAccess::ReadOnly);
    if (!opened) {
        return countOrFailure(opened.error());
    }
    const EspResult<std::uint8_t> stored =
        nvs_.getU8(*opened, kAbnormalCountKey);
    nvs_.close(*opened);
    if (!stored) {
        return countOrFailure(stored.error());
    }
    return *stored;
}

// uses-cert: stamp GOLD 462C-58AA-2574-E81A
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

// uses-cert: stamp GOLD AA14-BB9D-AC31-C2E3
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
