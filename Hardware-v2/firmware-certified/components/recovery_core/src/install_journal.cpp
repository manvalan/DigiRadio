// uses-cert: stamp-file GOLD C86A-57C0-D91F-97B9
/// @file
/// The tries and the end of an installation.

#include "recovery/install_journal.hpp"

#include "recovery/recovery_constants.hpp"

namespace recovery {

// uses-cert: stamp GOLD F964-F86D-CE9B-D680
InstallJournal::InstallJournal(IInstallRecord& record,
                               const core::Sha256Digest& digest) noexcept
    : record_(&record), digest_(&digest)
{
}

// uses-cert: stamp GOLD 7216-0731-1784-4D46
InstallAttempts InstallJournal::spent() const
{
    const auto kept = record_->read();
    if (kept && kept->digest == *digest_) {
        return kept->attempts;
    }
    return InstallAttempts::fixed(0);
}

// uses-cert: stamp GOLD B1CA-FE22-5BBA-7D49
bool InstallJournal::exhausted() const
{
    return spent().value() >= kInstallAttemptsMax;
}

// uses-cert: stamp GOLD F669-4BFC-2B37-D8B3
std::expected<void, InstallRefusal> InstallJournal::spendOne()
{
    const auto next = InstallAttempts::make(
        static_cast<std::uint8_t>(spent().value() + 1));
    if (!next) {
        return std::unexpected(InstallRefusal::AttemptsExhausted);
    }
    return save(*next, InstallStage::Writing);
}

// uses-cert: stamp GOLD 4EEC-1ABD-9589-90F8
std::expected<void, InstallRefusal> InstallJournal::close(InstallStage end)
{
    const auto kept = record_->read();
    if (kept && kept->digest == *digest_ && kept->stage == end) {
        return {};
    }
    return save(spent(), end);
}

// uses-cert: stamp GOLD 26E1-593B-6BB6-AC07
std::expected<void, InstallRefusal> InstallJournal::save(
    InstallAttempts attempts, InstallStage stage)
{
    if (!record_->save({*digest_, attempts, stage})) {
        return std::unexpected(InstallRefusal::Record);
    }
    return {};
}

}  // namespace recovery
