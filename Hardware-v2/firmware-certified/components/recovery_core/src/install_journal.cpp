// uses-cert: stamp-file GOLD D211-A76C-3BD1-C4BF
/// @file
/// The tries and the end of an installation.

#include "recovery/install_journal.hpp"

#include "recovery/recovery_constants.hpp"

namespace recovery {

// uses-cert: stamp GOLD DD1D-E587-A315-D87B
InstallJournal::InstallJournal(IInstallRecord& record,
                               const core::Sha256Digest& digest) noexcept
    : record_(&record), digest_(&digest)
{
}

// uses-cert: stamp GOLD A7A8-B953-96E2-E36B
InstallAttempts InstallJournal::spent() const
{
    const auto kept = record_->read();
    if (kept && kept->digest == *digest_) {
        return kept->attempts;
    }
    return InstallAttempts::fixed(0);
}

// uses-cert: stamp GOLD E85A-3D80-D153-90C9
bool InstallJournal::exhausted() const
{
    return spent().value() >= kInstallAttemptsMax;
}

// uses-cert: stamp GOLD D7DA-F82F-44D0-D8A3
bool InstallJournal::touched() const
{
    const auto kept = record_->read();
    return kept && kept->stage == InstallStage::Erasing;
}

// uses-cert: stamp GOLD 0F31-9EDD-4124-2ACF
std::expected<void, InstallRefusal> InstallJournal::markTouched()
{
    return close(InstallStage::Erasing);
}

// uses-cert: stamp GOLD A6ED-65BE-D816-5097
std::optional<OldImage> InstallJournal::previous() const
{
    const auto kept = record_->read();
    if (!kept) {
        return std::nullopt;
    }
    return kept->previous;
}

// uses-cert: stamp GOLD BF4F-AFDD-F2A4-1543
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

// uses-cert: stamp GOLD 17B8-EB66-285B-E9EA
std::expected<void, InstallRefusal> InstallJournal::close(InstallStage end)
{
    const auto kept = record_->read();
    if (kept && kept->digest == *digest_ && kept->stage == end) {
        return {};
    }
    return save(spent(), end, previous());
}

// uses-cert: stamp GOLD 7D80-7BD2-0B44-25F1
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
