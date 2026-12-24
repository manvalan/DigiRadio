// uses-cert: stamp-file GOLD 587D-F817-AFC1-2A14
/// @file
/// The tries and the end of an installation.

#include "recovery/install_journal.hpp"

#include "recovery/recovery_constants.hpp"

namespace recovery {

// uses-cert: stamp GOLD 3F5E-2C73-7661-06D5
InstallJournal::InstallJournal(IInstallRecord& record,
                               const core::Sha256Digest& digest) noexcept
    : record_(&record), digest_(&digest)
{
}

// uses-cert: stamp GOLD 272E-0364-0369-E939
InstallAttempts InstallJournal::spent() const
{
    const auto kept = record_->read();
    if (kept && kept->digest == *digest_) {
        return kept->attempts;
    }
    return InstallAttempts::fixed(0);
}

// uses-cert: stamp GOLD 66ED-526E-53D1-56B1
bool InstallJournal::exhausted() const
{
    return spent().value() >= kInstallAttemptsMax;
}

// uses-cert: stamp GOLD 960A-A56D-B2AA-C884
bool InstallJournal::touched() const
{
    const auto kept = record_->read();
    return kept && kept->stage == InstallStage::Erasing;
}

// uses-cert: stamp GOLD 2D96-B109-E296-CB78
std::expected<void, InstallRefusal> InstallJournal::markTouched()
{
    return close(InstallStage::Erasing);
}

// uses-cert: stamp GOLD 032C-7D49-FC1A-0DA8
std::expected<void, InstallRefusal> InstallJournal::spendOne()
{
    const auto next = InstallAttempts::make(
        static_cast<std::uint8_t>(spent().value() + 1));
    if (!next) {
        return std::unexpected(InstallRefusal::AttemptsExhausted);
    }
    return save(*next,
                touched() ? InstallStage::Erasing : InstallStage::Verified);
}

// uses-cert: stamp GOLD AEEB-4BAA-DB7B-0F6B
std::expected<void, InstallRefusal> InstallJournal::close(InstallStage end)
{
    const auto kept = record_->read();
    if (kept && kept->digest == *digest_ && kept->stage == end) {
        return {};
    }
    return save(spent(), end);
}

// uses-cert: stamp GOLD 94E1-88A7-8D7F-3A9A
std::expected<void, InstallRefusal> InstallJournal::save(
    InstallAttempts attempts, InstallStage stage)
{
    if (!record_->save({*digest_, attempts, stage})) {
        return std::unexpected(InstallRefusal::Record);
    }
    return {};
}

}  // namespace recovery
