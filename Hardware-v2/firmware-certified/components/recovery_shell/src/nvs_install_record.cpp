// uses-cert: stamp-file GOLD 4EC8-6DA3-332B-87F6
/// @file
/// The layout of the stored record.

#include "recovery_shell/nvs_install_record.hpp"

#include <algorithm>
#include <array>

#include "recovery_shell/recovery_shell_constants.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 1B8A-D4E6-252C-F54F
std::optional<recovery::InstallRecord> NvsInstallRecord::read() const
{
    std::array<std::uint8_t, kRecordBytes> blob{};
    const auto size = blobs_.read(kInstallRecordKey, blob);
    if (!size || *size != kRecordBytes) {
        return std::nullopt;
    }
    return decode(blob);
}

// uses-cert: stamp GOLD AB70-2341-C8A7-E8E2
std::expected<void, recovery::RecordError> NvsInstallRecord::save(
    const recovery::InstallRecord& record)
{
    std::array<std::uint8_t, kRecordBytes> blob{};
    blob.front() = kInstallRecordVersion;
    std::ranges::copy(record.digest.bytes(),
                      blob.begin() + kRecordDigestAt);
    blob[kRecordAttemptsAt] = record.attempts.value();
    blob[kRecordStageAt] = static_cast<std::uint8_t>(record.stage);
    if (!blobs_.write(kInstallRecordKey, blob)) {
        return std::unexpected(recovery::RecordError::Failed);
    }
    return {};
}

// uses-cert: stamp GOLD 18C2-E6F8-2FC6-4696
std::optional<recovery::InstallRecord> NvsInstallRecord::decode(
    std::span<const std::uint8_t> blob)
{
    const auto attempts =
        recovery::InstallAttempts::make(blob[kRecordAttemptsAt]);
    const auto last =
        static_cast<std::uint8_t>(recovery::InstallStage::Failed);
    if (blob.front() != kInstallRecordVersion || !attempts ||
        blob[kRecordStageAt] > last) {
        return std::nullopt;
    }
    std::array<std::uint8_t, core::Sha256Tag::kLength> digest{};
    std::ranges::copy(blob.subspan(kRecordDigestAt, digest.size()),
                      digest.begin());
    return recovery::InstallRecord{
        core::Sha256Digest{digest}, *attempts,
        static_cast<recovery::InstallStage>(blob[kRecordStageAt])};
}

}  // namespace recovery_shell
