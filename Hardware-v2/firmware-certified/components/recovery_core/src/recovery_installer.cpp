// uses-cert: stamp-file GOLD C1C9-37E8-C0F8-E63F
/// @file
/// The moves of the installer.

#include "recovery/recovery_installer.hpp"

#include "recovery/image_check.hpp"
#include "recovery/install_gate.hpp"
#include "recovery/interrupted_slot.hpp"
#include "recovery/recovery_constants.hpp"

namespace recovery {

namespace {

/// The image of the entry, downloaded and checked.
// uses-cert: stamp GOLD 1BA1-8107-42A5-3004
std::expected<void, InstallRefusal> download(const InstallerPorts& ports,
                                             const RecoveryEntry& entry)
{
    if (!ports.source.fetch(entry)) {
        return std::unexpected(InstallRefusal::Download);
    }
    return ImageCheck::check(entry, ports.source.image(), ports.sha);
}

/// The record says the slot is touched before the first erase does it.
// uses-cert: stamp GOLD 3768-40C5-85C4-BCDF
std::expected<void, InstallRefusal> markedBeforeErase(InstallJournal& journal,
                                                      InstallStage next)
{
    if (next != InstallStage::Erasing) {
        return {};
    }
    return journal.markTouched();
}

}  // namespace

// uses-cert: stamp GOLD 1FDB-5914-8D1D-49EB
RecoveryInstaller::RecoveryInstaller(const InstallerPorts& ports,
                                     const RecoveryEntry& entry) noexcept
    : ports_(ports), entry_(&entry), journal_(ports.record, entry.fileDigest())
{
}

// uses-cert: stamp GOLD 3076-67E7-F7C7-058F
std::expected<InstallStage, InstallRefusal> RecoveryInstaller::tick()
{
    failure_.reset();
    move();
    if (failure_) {
        return std::unexpected(*failure_);
    }
    return stage_;
}

// uses-cert: stamp GOLD F054-1BC2-5847-82EC
void RecoveryInstaller::move()
{
    switch (stage_) {
    case InstallStage::Idle:
    case InstallStage::Done:
    case InstallStage::Failed:
        open();
        break;
    case InstallStage::Fetching:
        fetch();
        break;
    case InstallStage::Verified:
        commit();
        break;
    case InstallStage::Recording:
        record();
        break;
    default:
        write();
        break;
    }
}

// uses-cert: stamp GOLD 4E36-C6D5-40E9-6256
void RecoveryInstaller::open()
{
    if (retryAt_ && ports_.clock.now() < *retryAt_) {
        halt(InstallRefusal::RetryLater);
        return;
    }
    const auto passed = InstallGate::pass(ports_, *entry_);
    if (!passed) {
        halt(InterruptedSlot::judge(ports_, *entry_, journal_,
                                    passed.error()));
        return;
    }
    stage_ = InstallStage::Fetching;
}

// uses-cert: stamp GOLD A4A3-C4EB-0A0B-22AA
void RecoveryInstaller::fetch()
{
    const auto checked = download(ports_, *entry_);
    if (!checked) {
        retryAt_ = ports_.clock.now() + kFetchRetry;
        halt(checked.error());
        return;
    }
    stage_ = InstallStage::Verified;
}

// uses-cert: stamp GOLD 9269-408D-0C77-40F9
void RecoveryInstaller::commit()
{
    const auto counted = InstallGate::pass(ports_, *entry_)
                             .and_then([this] { return journal_.spendOne(); });
    if (!counted) {
        halt(counted.error());
        return;
    }
    writer_.emplace(ports_.flash, *entry_, ports_.source.image());
    stage_ = InstallStage::Erasing;
}

// uses-cert: stamp GOLD 03EC-93B1-1B6C-8302
void RecoveryInstaller::write()
{
    const auto moved = markedBeforeErase(journal_, stage_).and_then([this] {
        return writer_->step();
    });
    if (!moved) {
        halt(moved.error());
        return;
    }
    stage_ = *moved == InstallStage::Done ? InstallStage::Recording : *moved;
}

// uses-cert: stamp GOLD E359-4BA7-4757-8298
void RecoveryInstaller::record()
{
    const auto closed = journal_.close(InstallStage::Done);
    if (!closed) {
        halt(closed.error());
        return;
    }
    release();
    stage_ = InstallStage::Done;
}

// uses-cert: stamp GOLD 01E1-C81A-7550-447A
InstallStage RecoveryInstaller::restingStage(InstallRefusal refusal) const
{
    if (refusal == InstallRefusal::AlreadyInstalled) {
        return InstallStage::Done;
    }
    const bool lastTryFailed = writer_.has_value() && journal_.exhausted();
    if (refusal == InstallRefusal::AttemptsExhausted || lastTryFailed) {
        return InstallStage::Failed;
    }
    return InstallStage::Idle;
}

// uses-cert: stamp GOLD CEB5-B69B-7FBC-6739
void RecoveryInstaller::halt(InstallRefusal refusal)
{
    const InstallStage rest = restingStage(refusal);
    const bool recorded = rest == InstallStage::Idle ||
                          journal_.close(rest).has_value();
    failure_ = recorded ? refusal : InstallRefusal::Record;
    stage_ = recorded ? rest : InstallStage::Idle;
    release();
}

// uses-cert: stamp GOLD 7BA2-9FF3-EB11-CE96
void RecoveryInstaller::release()
{
    writer_.reset();
    ports_.source.discard();
}

}  // namespace recovery
