// uses-cert: stamp-file GOLD 43FE-0A23-0A1C-4691
/// @file
/// Read and write of the note of the restart after a failed rejection.

#include "boot_shell/nvs_reject_restart_note.hpp"

#include <array>
#include <cstdint>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/shell_constants.hpp"
#include "core/ids.hpp"

namespace boot_shell {

namespace {

/// A missing namespace or key, or one of another length, notes nothing; any
/// other code means the storage could not be read.
// uses-cert: stamp GOLD CFE3-2D9B-AB3D-7DED
std::expected<boot::RejectRestartMade, boot::HistoryError> absentOrFailed(
    EspCode code) noexcept
{
    if (code == kEspErrNvsNotFound || code == kEspErrNvsInvalidLength) {
        return boot::RejectRestartMade::No;
    }
    return std::unexpected(boot::HistoryError::ReadFailed);
}

}  // namespace

// uses-cert: stamp GOLD 69A0-DA8A-D758-DB18
NvsRejectRestartNote::NvsRejectRestartNote(IEspNvsApi& nvs,
                                           const IEspAppApi& app) noexcept
    : nvs_(nvs), app_(app)
{
}

/// A namespace never written means nothing is noted yet.
std::expected<boot::RejectRestartMade, boot::HistoryError>
// uses-cert: stamp GOLD 3490-E1C8-539C-612D
NvsRejectRestartNote::read() const noexcept
{
    const auto opened =
        nvs_.open(kBootGuardNamespace, NvsAccess::ReadOnly);
    if (!opened) {
        return absentOrFailed(opened.error());
    }
    const auto made = compare(*opened);
    nvs_.close(*opened);
    return made;
}

// uses-cert: stamp GOLD 2695-683F-D8A7-B3E8
std::expected<void, boot::HistoryError> NvsRejectRestartNote::record() noexcept
{
    const auto opened =
        nvs_.open(kBootGuardNamespace, NvsAccess::ReadWrite);
    if (!opened) {
        return std::unexpected(boot::HistoryError::WriteFailed);
    }
    const core::Sha256Digest running = app_.runningImageDigest();
    auto written = nvs_.setBlob(*opened, kRejectRestartKey, running.bytes());
    if (written) {
        written = nvs_.commit(*opened);
    }
    nvs_.close(*opened);
    if (!written) {
        return std::unexpected(boot::HistoryError::WriteFailed);
    }
    return {};
}

/// A blob of another length is not a digest of this image.
std::expected<boot::RejectRestartMade, boot::HistoryError>
// uses-cert: stamp GOLD E7D1-1B1B-CCA5-18C3
NvsRejectRestartNote::compare(NvsSessionId session) const noexcept
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> stored{};
    const auto read = nvs_.getBlob(session, kRejectRestartKey, stored);
    if (!read) {
        return absentOrFailed(read.error());
    }
    const bool same = *read == stored.size() &&
                      core::Sha256Digest{stored} == app_.runningImageDigest();
    return same ? boot::RejectRestartMade::Yes : boot::RejectRestartMade::No;
}

}  // namespace boot_shell
