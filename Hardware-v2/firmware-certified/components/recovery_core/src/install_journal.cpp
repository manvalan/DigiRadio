// uses-cert: stamp-file GOLD E8F0-CB67-E210-5A40
/// @file
/// The tries and the end of an installation.

#include "recovery/install_journal.hpp"

#include "recovery/recovery_constants.hpp"

namespace recovery {

// uses-cert: stamp GOLD 3C3F-AC57-4DB0-33F5
InstallJournal::InstallJournal(IInstallRecord& record,
                               const core::Sha256Digest& digest) noexcept
    : record_(&record), digest_(&digest)
{
}

// uses-cert: stamp GOLD A7BB-C100-D58F-5EE0
InstallAttempts InstallJournal::spent() const
{
    const auto kept = record_->read();
    if (kept && kept->digest == *digest_) {
        return kept->attempts;
    }
    return InstallAttempts::fixed(0);
}

// uses-cert: stamp GOLD 0FD5-7A7F-3E99-76CF
bool InstallJournal::exhausted() const
{
    return spent().value() >= kInstallAttemptsMax;
}

// uses-cert: stamp GOLD CDA0-D6D5-59F0-4CB6
bool InstallJournal::touched() const
{
    const auto kept = record_->read();
    return kept && kept->stage == InstallStage::Erasing;
}

// uses-cert: stamp GOLD 38E5-DA4B-7B7D-869F
std::expected<void, InstallRefusal> InstallJournal::markTouched()
{
    return close(InstallStage::Erasing);
}

// uses-cert: stamp GOLD 909A-C1A7-FC1D-25F7
std::optional<OldImage> InstallJournal::previous() const
{
    const auto kept = record_->read();
    if (!kept) {
        return std::nullopt;
    }
    return kept->previous;
}

// uses-cert: stamp GOLD 68D2-42BE-2340-324B
std::expected<void, InstallRefusal> InstallJournal::spendOne(
    const std::optional<OldImage>& old)
{
    const InstallAttempts before = spent();
    const auto next = exhausted()
                          ? before
                          : InstallAttempts::make(static_cast<std::uint8_t>(
                                                      before.value() + 1))
                                .value_or(before);
    return save(next,
                touched() ? InstallStage::Erasing : InstallStage::Verified,
                old);
}

// uses-cert: stamp GOLD E62E-2042-8892-3035
std::expected<void, InstallRefusal> InstallJournal::close(InstallStage end)
{
    const auto kept = record_->read();
    if (kept && kept->digest == *digest_ && kept->stage == end) {
        return {};
    }
    return save(spent(), end, previous());
}

// uses-cert: stamp GOLD B4D1-56C9-51C5-3C03
std::expected<void, InstallRefusal> InstallJournal::save(
    InstallAttempts attempts, InstallStage stage,
    const std::optional<OldImage>& old)
{
    if (!record_->save({*digest_, attempts, stage, old})) {
        return std::unexpected(InstallRefusal::Record);
    }
    return {};
}

}  // namespace recovery
