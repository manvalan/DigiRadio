// uses-cert: stamp-file GOLD 014B-8D74-58C4-7C95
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
// uses-cert: stamp GOLD 5636-B126-D5F7-6FD3
std::expected<std::uint8_t, boot::HistoryError> countOrFailure(
    EspCode code) noexcept
{
    if (code == kEspErrNvsNotFound) {
        return kNoStoredCount;
    }
    return std::unexpected(boot::HistoryError::ReadFailed);
}

}  // namespace

// uses-cert: stamp GOLD 5C33-39AA-88BB-7B9E
NvsResetHistory::NvsResetHistory(IEspResetApi& reset, IEspNvsApi& nvs,
                                 const IEspAppApi& app) noexcept
    : reset_(reset), nvs_(nvs), app_(app)
{
}

// uses-cert: stamp GOLD 9E54-9977-CE8C-E263
boot::ResetKind NvsResetHistory::lastReset() const noexcept
{
    return boot::mapResetReason(rawResetFromChip(reset_.resetCauseCode()));
}

// uses-cert: stamp GOLD 1B3A-AC9B-9CEE-A9D3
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

// uses-cert: stamp GOLD 0118-38A6-6754-C0D6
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

// uses-cert: stamp GOLD 7828-2FE5-304B-E61A
std::expected<std::uint8_t, boot::HistoryError> NvsResetHistory::brownoutCount()
    const noexcept
{
    const auto opened = nvs_.open(kBootGuardNamespace, NvsAccess::ReadOnly);
    if (!opened) {
        return countOrFailure(opened.error());
    }
    const EspResult<std::uint8_t> stored =
        nvs_.getU8(*opened, kBrownoutCountKey);
    nvs_.close(*opened);
    if (!stored) {
        return countOrFailure(stored.error());
    }
    return *stored;
}

// uses-cert: stamp GOLD 405F-D920-D9E1-16DD
std::expected<void, boot::HistoryError> NvsResetHistory::storeBrownoutCount(
    std::uint8_t count) noexcept
{
    const auto opened = nvs_.open(kBootGuardNamespace, NvsAccess::ReadWrite);
    if (!opened) {
        return std::unexpected(boot::HistoryError::WriteFailed);
    }
    EspResult<void> written = nvs_.setU8(*opened, kBrownoutCountKey, count);
    if (written) {
        written = nvs_.commit(*opened);
    }
    nvs_.close(*opened);
    if (!written) {
        return std::unexpected(boot::HistoryError::WriteFailed);
    }
    return {};
}

// uses-cert: stamp GOLD D218-8338-AA35-C2AE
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

// uses-cert: stamp GOLD CB6C-FC17-956D-2995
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
// uses-cert: stamp GOLD 0B17-F514-E02B-47BB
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
// uses-cert: stamp GOLD 762B-D0D5-8FBE-500E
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
