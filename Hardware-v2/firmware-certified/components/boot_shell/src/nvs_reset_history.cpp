// uses-cert: stamp-file GOLD 886E-79C5-E2CF-551D
/// @file
/// Reset cause and abnormal-reset counter, from the chip reset code and the
/// boot guard's NVS namespace.

#include "boot_shell/nvs_reset_history.hpp"

#include <array>
#include <cstdint>
#include <expected>

#include "boot/reset_reason.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/reset_cause.hpp"
#include "boot_shell/shell_constants.hpp"
#include "core/ids.hpp"

namespace boot_shell {

namespace {

/// A namespace or key that was never written means nothing is stored yet.
/// Any other code means the storage could not be read.
// uses-cert: stamp GOLD E153-B907-C244-A865
std::expected<std::uint8_t, boot::HistoryError> countOrFailure(
    EspCode code) noexcept
{
    if (code == kEspErrNvsNotFound) {
        return kNoStoredCount;
    }
    return std::unexpected(boot::HistoryError::ReadFailed);
}

}  // namespace

// uses-cert: stamp GOLD C82D-BDE9-1EC0-3E80
NvsResetHistory::NvsResetHistory(IEspResetApi& reset, IEspNvsApi& nvs,
                                 const IEspAppApi& app) noexcept
    : reset_(reset), nvs_(nvs), app_(app)
{
}

// uses-cert: stamp GOLD 3112-EF2D-22DA-4811
boot::ResetKind NvsResetHistory::lastReset() const noexcept
{
    return boot::mapResetReason(rawResetFromChip(reset_.resetCauseCode()));
}

// uses-cert: stamp GOLD C367-3B53-E661-7E46
std::expected<std::uint8_t, boot::HistoryError> NvsResetHistory::abnormalCount()
    const noexcept
{
    const EspResult<NvsSessionId> opened =
        nvs_.open(kBootGuardNamespace, NvsAccess::ReadOnly);
    if (!opened) {
        return countOrFailure(opened.error());
    }
    const EspResult<std::uint8_t> stored = readCount(*opened);
    nvs_.close(*opened);
    if (!stored) {
        return countOrFailure(stored.error());
    }
    return *stored;
}

// uses-cert: stamp GOLD EC08-45F7-27DF-90CA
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

// uses-cert: stamp GOLD B52A-AD25-13F3-0A7A
EspResult<std::uint8_t> NvsResetHistory::readCount(
    NvsSessionId session) const noexcept
{
    const EspResult<bool> same = isOfRunningImage(session);
    if (!same) {
        return std::unexpected(same.error());
    }
    if (!*same) {
        return kNoStoredCount;
    }
    return nvs_.getU8(session, kAbnormalCountKey);
}

// uses-cert: stamp GOLD A38B-23C7-CCD2-C0B4
EspResult<bool> NvsResetHistory::isOfRunningImage(
    NvsSessionId session) const noexcept
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> stored{};
    const auto read = nvs_.getBlob(session, kAbnormalImageKey, stored);
    if (read) {
        return *read == stored.size() &&
               core::Sha256Digest{stored} == app_.runningImageDigest();
    }
    if (read.error() == kEspErrNvsNotFound ||
        read.error() == kEspErrNvsInvalidLength) {
        return false;
    }
    return std::unexpected(read.error());
}

/// A digest that cannot be read is written again.
// uses-cert: stamp GOLD A5FC-BF8D-77F1-9B67
EspResult<void> NvsResetHistory::bindRunningImage(
    NvsSessionId session) noexcept
{
    if (isOfRunningImage(session).value_or(false)) {
        return {};
    }
    const core::Sha256Digest running = app_.runningImageDigest();
    return nvs_.setBlob(session, kAbnormalImageKey, running.bytes());
}

/// The count goes first: a power cut before the digest leaves a counter of
/// another image, never the new image with the count of the old one.
// uses-cert: stamp GOLD 347C-51D7-A501-7CF7
EspResult<void> NvsResetHistory::writeCount(NvsSessionId session,
                                           std::uint8_t count) noexcept
{
    const EspResult<void> set = nvs_.setU8(session, kAbnormalCountKey, count);
    if (!set) {
        return set;
    }
    const EspResult<void> bound = bindRunningImage(session);
    if (!bound) {
        return bound;
    }
    return nvs_.commit(session);
}

}  // namespace boot_shell
