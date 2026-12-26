// uses-cert: stamp-file GOLD C78F-6C5A-1ECB-B8B9
/// @file
/// The layout of the stored record.

#include "recovery_shell/nvs_install_record.hpp"

#include <algorithm>
#include <vector>
#include <array>

#include "boot/byte_size.hpp"
#include "core/little_endian.hpp"
#include "recovery_shell/recovery_shell_constants.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD DDA3-759D-A7C5-B2B1
std::optional<recovery::InstallRecord> NvsInstallRecord::read() const
{
    std::array<std::uint8_t, kRecordBytes> blob{};
    const auto size = blobs_.read(kInstallRecordKey, blob);
    if (!size || *size != kRecordBytes) {
        return std::nullopt;
    }
    return decode(blob);
}

// uses-cert: stamp GOLD 2E25-6AD2-32DD-E48F
std::expected<void, recovery::RecordError> NvsInstallRecord::save(
    const recovery::InstallRecord& record)
{
    std::array<std::uint8_t, kRecordBytes> blob{};
    blob.front() = kInstallRecordVersion;
    std::ranges::copy(record.digest.bytes(),
                      blob.begin() + kRecordDigestAt);
    blob[kRecordAttemptsAt] = record.attempts.value();
    blob[kRecordStageAt] = static_cast<std::uint8_t>(record.stage);
    if (record.previous) {
        encodeOld(*record.previous, blob);
    }
    if (!blobs_.write(kInstallRecordKey, blob)) {
        return std::unexpected(recovery::RecordError::Failed);
    }
    return {};
}

// uses-cert: stamp GOLD 4601-8F87-FFC9-B711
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
        static_cast<recovery::InstallStage>(blob[kRecordStageAt]),
        decodeOld(blob)};
}

/// A length that is zero, or fits no slot, is no old image.
// uses-cert: stamp GOLD 9734-91A9-249F-91E8
std::optional<recovery::OldImage> NvsInstallRecord::decodeOld(
    std::span<const std::uint8_t> blob)
{
    const auto size = recovery::ImageSize::make(
        boot::byteSize(core::readU32Le(blob, kRecordOldSizeAt)));
    if (!size) {
        return std::nullopt;
    }
    std::array<std::uint8_t, core::Sha256Tag::kLength> digest{};
    std::ranges::copy(blob.subspan(kRecordOldDigestAt, digest.size()),
                      digest.begin());
    return recovery::OldImage{*size, core::Sha256Digest{digest}};
}

// uses-cert: stamp GOLD BF95-5F9D-50FC-BD44
void NvsInstallRecord::encodeOld(const recovery::OldImage& old,
                                 std::span<std::uint8_t> blob)
{
    std::vector<std::uint8_t> size;
    core::appendU32Le(size,
                      static_cast<std::uint32_t>(old.size.value().value()));
    std::ranges::copy(size, blob.begin() + kRecordOldSizeAt);
    std::ranges::copy(old.digest.bytes(),
                      blob.begin() + kRecordOldDigestAt);
}

}  // namespace recovery_shell
