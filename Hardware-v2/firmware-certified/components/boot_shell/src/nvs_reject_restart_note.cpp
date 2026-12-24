// uses-cert: stamp-file GOLD 8687-1BB1-1BEA-1310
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
// uses-cert: stamp GOLD C07F-351F-6F3E-1D1F
std::expected<boot::RejectRestartMade, boot::HistoryError> absentOrFailed(
    EspCode code) noexcept
{
    if (code == kEspErrNvsNotFound || code == kEspErrNvsInvalidLength) {
        return boot::RejectRestartMade::No;
    }
    return std::unexpected(boot::HistoryError::ReadFailed);
}

}  // namespace

// uses-cert: stamp GOLD 2C85-2A90-6A51-37EC
NvsRejectRestartNote::NvsRejectRestartNote(IEspNvsApi& nvs,
                                           const IEspAppApi& app) noexcept
    : nvs_(nvs), app_(app)
{
}

/// A namespace never written means nothing is noted yet.
std::expected<boot::RejectRestartMade, boot::HistoryError>
// uses-cert: stamp GOLD 4986-3E9F-787D-C98D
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

// uses-cert: stamp GOLD 0DFF-09F5-5A88-03A7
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
// uses-cert: stamp GOLD 908F-3C48-52B1-F028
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
