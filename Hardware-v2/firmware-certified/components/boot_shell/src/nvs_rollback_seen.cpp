// uses-cert: stamp-file GOLD 608C-F98E-148F-E7A7
/// @file
/// Read and write of the last rolled back image dealt with.

#include "boot_shell/nvs_rollback_seen.hpp"

#include <array>
#include <cstdint>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

namespace {

/// Nothing stored is an image not dealt with; other codes are failures.
// uses-cert: stamp GOLD 7A36-B18B-97A0-3094
std::expected<boot::RollbackNoted, boot::HistoryError> absentOrFailed(
    EspCode code) noexcept
{
    if (code == kEspErrNvsNotFound || code == kEspErrNvsInvalidLength) {
        return boot::RollbackNoted::No;
    }
    return std::unexpected(boot::HistoryError::ReadFailed);
}

}  // namespace

// uses-cert: stamp GOLD D152-E95E-31B3-AEBB
NvsRollbackSeen::NvsRollbackSeen(IEspNvsApi& nvs) noexcept : nvs_(nvs) {}

/// A missing namespace or key, or one of another length, notes nothing.
// uses-cert: stamp GOLD 18C9-786E-B712-1511
std::expected<boot::RollbackNoted, boot::HistoryError> NvsRollbackSeen::read(
    const core::Sha256Digest& image) const noexcept
{
    const auto opened = nvs_.open(kBootGuardNamespace, NvsAccess::ReadOnly);
    if (!opened) {
        return absentOrFailed(opened.error());
    }
    std::array<std::uint8_t, core::Sha256Tag::kLength> stored{};
    const auto read = nvs_.getBlob(*opened, kRollbackSeenKey, stored);
    nvs_.close(*opened);
    if (!read) {
        return absentOrFailed(read.error());
    }
    const bool same =
        *read == stored.size() && core::Sha256Digest{stored} == image;
    return same ? boot::RollbackNoted::Yes : boot::RollbackNoted::No;
}

// uses-cert: stamp GOLD 824C-FB11-A0F2-91F3
std::expected<void, boot::HistoryError> NvsRollbackSeen::record(
    const core::Sha256Digest& image) noexcept
{
    const auto opened = nvs_.open(kBootGuardNamespace, NvsAccess::ReadWrite);
    if (!opened) {
        return std::unexpected(boot::HistoryError::WriteFailed);
    }
    auto written = nvs_.setBlob(*opened, kRollbackSeenKey, image.bytes());
    if (written) {
        written = nvs_.commit(*opened);
    }
    nvs_.close(*opened);
    if (!written) {
        return std::unexpected(boot::HistoryError::WriteFailed);
    }
    return {};
}

}  // namespace boot_shell
