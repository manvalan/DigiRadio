// uses-cert: stamp-file GOLD FFC0-8F59-866C-AD7C
/// @file
/// Read and write of the note of the last switch to the safe image.

#include "boot_shell/nvs_safe_switch_note.hpp"

#include <array>
#include <cstdint>
#include <utility>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

namespace {

/// The note as stored: one byte.
using StoredReason = std::array<std::uint8_t, 1>;

/// What a read finds.
using Noted = std::expected<std::optional<boot::SafeSwitchReason>,
                            boot::HistoryError>;

/// A missing namespace or key notes nothing; any other code means the note
/// could not be read.
// uses-cert: stamp GOLD ED83-F156-8F86-197D
Noted absentOrFailed(EspCode code) noexcept
{
    if (code == kEspErrNvsNotFound) {
        return std::optional<boot::SafeSwitchReason>{};
    }
    return std::unexpected(boot::HistoryError::ReadFailed);
}

/// The reason a stored byte names; a byte that names none is a failure.
// uses-cert: stamp GOLD A8E2-7883-6B67-0EB9
Noted reasonOf(std::uint8_t stored) noexcept
{
    if (stored > std::to_underlying(boot::SafeSwitchReason::GuardUnreadable)) {
        return std::unexpected(boot::HistoryError::ReadFailed);
    }
    return static_cast<boot::SafeSwitchReason>(stored);
}

/// The note of an open session.
// uses-cert: stamp GOLD 4A54-094B-69B7-AAAF
Noted noteOf(IEspNvsApi& nvs, NvsSessionId session) noexcept
{
    StoredReason stored{};
    const auto read = nvs.getBlob(session, kSafeSwitchKey, stored);
    if (!read) {
        return absentOrFailed(read.error());
    }
    if (*read != stored.size()) {
        return std::unexpected(boot::HistoryError::ReadFailed);
    }
    return reasonOf(stored.front());
}

}  // namespace

// uses-cert: stamp GOLD CF9E-4D01-5CDB-366F
NvsSafeSwitchNote::NvsSafeSwitchNote(IEspNvsApi& nvs) noexcept : nvs_(nvs) {}

// uses-cert: stamp GOLD D3F5-8CA8-DE92-6D56
Noted NvsSafeSwitchNote::read() const noexcept
{
    const auto opened = nvs_.open(kBootGuardNamespace, NvsAccess::ReadOnly);
    if (!opened) {
        return absentOrFailed(opened.error());
    }
    const Noted noted = noteOf(nvs_, *opened);
    nvs_.close(*opened);
    return noted;
}

// uses-cert: stamp GOLD AD0D-6ABD-FBF4-CE1B
std::expected<void, boot::HistoryError> NvsSafeSwitchNote::record(
    boot::SafeSwitchReason reason) noexcept
{
    const auto opened = nvs_.open(kBootGuardNamespace, NvsAccess::ReadWrite);
    if (!opened) {
        return std::unexpected(boot::HistoryError::WriteFailed);
    }
    const StoredReason stored{std::to_underlying(reason)};
    auto written = nvs_.setBlob(*opened, kSafeSwitchKey, stored);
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
