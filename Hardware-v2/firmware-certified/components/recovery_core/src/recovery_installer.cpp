// uses-cert: stamp-file GOLD CEB3-EE6D-DA34-977C
/// @file
/// The moves of the installer.

#include "recovery/recovery_installer.hpp"

#include "recovery/image_check.hpp"
#include "recovery/install_gate.hpp"
#include "recovery/interrupted_slot.hpp"
#include "recovery/recovery_constants.hpp"
#include "recovery/slot_preservation.hpp"

namespace recovery {

namespace {

/// The image of the entry, downloaded and checked.
// uses-cert: stamp GOLD 3A38-5631-67F5-B943
std::expected<void, InstallRefusal> download(const InstallerPorts& ports,
                                             const RecoveryEntry& entry)
{
    if (!ports.source.fetch(entry)) {
        return std::unexpected(InstallRefusal::Download);
    }
    return ImageCheck::check(entry, ports.source.image(), ports.sha);
}

/// The record says the slot is touched before the first erase does it.
// uses-cert: stamp GOLD 9527-3E5D-7B38-806D
std::expected<void, InstallRefusal> markedBeforeErase(InstallJournal& journal,
                                                      InstallStage next)
{
    if (next != InstallStage::Erasing) {
        return {};
    }
    return journal.markTouched();
}

/// Where the installer rests after a refusal.
// uses-cert: stamp GOLD 608B-DDFC-132B-DCC8
InstallStage restingStage(InstallRefusal refusal, const InstallJournal& journal)
{
    if (refusal == InstallRefusal::AlreadyInstalled) {
        return InstallStage::Done;
    }
    if (refusal == InstallRefusal::AttemptsExhausted) {
        return InstallStage::Failed;
    }
    return journal.touched() ? InstallStage::Retrying : InstallStage::Idle;
}

/// True for the two ends that are recorded.
// uses-cert: stamp GOLD 94A9-CE1F-CCD1-2EC5
bool isEnd(InstallStage stage) noexcept
{
    return stage == InstallStage::Done || stage == InstallStage::Failed;
}

/// True where nothing is under way.
// uses-cert: stamp GOLD A584-DC21-1EAC-0729
bool isResting(InstallStage stage) noexcept
{
    return isEnd(stage) || stage == InstallStage::Idle ||
           stage == InstallStage::Retrying;
}

/// Where the installer rests and why, once the end, if it is one, is
/// recorded.
// uses-cert: stamp GOLD A6A0-3EB7-30C2-5570
struct Rest {
    /// The stage that comes next.
    InstallStage stage;
    /// Why the move stopped.
    InstallRefusal refusal;
};

/// An end that cannot be recorded is no end.
// uses-cert: stamp GOLD 4AB5-AD22-5043-09A6
Rest restAfter(InstallRefusal refusal, InstallJournal& journal)
{
    const InstallStage rest = restingStage(refusal, journal);
    if (isEnd(rest) && !journal.close(rest)) {
        return {InstallStage::Idle, InstallRefusal::Record};
    }
    return {rest, refusal};
}

/// Drops the write and the download; an end drops the old image too.
// uses-cert: stamp GOLD 5E00-6423-8960-960C
void drop(std::optional<SlotImageWriter>& writer, const InstallerPorts& ports,
          InstallStage stage)
{
    writer.reset();
    ports.source.discard();
    if (isEnd(stage)) {
        ports.target.backup.discard();
    }
}

}  // namespace

// uses-cert: stamp GOLD 09BD-5F43-F868-35DB
RecoveryInstaller::RecoveryInstaller(const InstallerPorts& ports,
                                     const RecoveryEntry& entry) noexcept
    : ports_(ports), entry_(&entry), journal_(ports.record, entry.fileDigest())
{
}

// uses-cert: stamp GOLD D005-2ACE-87B5-0AEF
std::expected<InstallStage, InstallRefusal> RecoveryInstaller::tick()
{
    failure_.reset();
    move();
    if (failure_) {
        return std::unexpected(*failure_);
    }
    return stage_;
}

// uses-cert: stamp GOLD FFC3-69A1-2B67-6B22
void RecoveryInstaller::move()
{
    if (isResting(stage_)) {
        open();
        return;
    }
    switch (stage_) {
    case InstallStage::Fetching:
        fetch();
        break;
    case InstallStage::Verified:
        commit();
        break;
    case InstallStage::Recording:
        record();
        break;
    case InstallStage::Restoring:
        restore();
        break;
    default:
        write();
        break;
    }
}

// uses-cert: stamp GOLD F493-A9C1-DCBB-ECE3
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

// uses-cert: stamp GOLD 9729-8C51-EBCE-C6BC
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

// uses-cert: stamp GOLD ACB5-2CDF-5D69-161A
void RecoveryInstaller::commit()
{
    const auto counted =
        InstallGate::pass(ports_, *entry_)
            .and_then([this] {
                return SlotPreservation::preserve(ports_, journal_);
            })
            .and_then([this](const std::optional<OldImage>& old) {
                return journal_.spendOne(old);
            });
    if (!counted) {
        if (counted.error() == InstallRefusal::Backup) {
            retryAt_ = ports_.clock.now() + kFetchRetry;
        }
        halt(counted.error());
        return;
    }
    writer_.emplace(ports_.target.flash,
                    SlotImage{ports_.source.image(), entry_->fileDigest()});
    stage_ = InstallStage::Erasing;
}

// uses-cert: stamp GOLD C546-B811-0297-FD2E
void RecoveryInstaller::write()
{
    const auto moved = markedBeforeErase(journal_, stage_).and_then([this] {
        return writer_->step();
    });
    if (!moved) {
        abandon(moved.error());
        return;
    }
    stage_ = *moved == InstallStage::Done ? InstallStage::Recording : *moved;
}

/// A failed write of a touched slot waits. After the last try, the old image
/// goes back first, if this start still has it.
// uses-cert: stamp GOLD 3EFE-EE9C-4297-0065
void RecoveryInstaller::abandon(InstallRefusal refusal)
{
    if (!journal_.touched()) {
        halt(refusal);
        return;
    }
    retryAt_ = ports_.clock.now() + kTouchedRetry;
    const auto old = ports_.target.backup.kept();
    if (!journal_.exhausted() || !old) {
        halt(refusal);
        return;
    }
    writer_.emplace(ports_.target.flash, *old);
    stage_ = InstallStage::Restoring;
}

/// The old image read back: the slot is intact and the tries are over.
// uses-cert: stamp GOLD D6A0-D00D-6309-7A95
void RecoveryInstaller::restore()
{
    const auto moved = writer_->step();
    if (!moved) {
        halt(moved.error());
        return;
    }
    if (*moved == InstallStage::Done) {
        halt(InstallRefusal::AttemptsExhausted);
    }
}

// uses-cert: stamp GOLD F6DB-9669-96E2-600F
void RecoveryInstaller::record()
{
    const auto closed = journal_.close(InstallStage::Done);
    if (!closed) {
        halt(closed.error());
        return;
    }
    stage_ = InstallStage::Done;
    drop(writer_, ports_, stage_);
}

// uses-cert: stamp GOLD 9176-930B-DA45-46E2
void RecoveryInstaller::halt(InstallRefusal refusal)
{
    const Rest rest = restAfter(refusal, journal_);
    failure_ = rest.refusal;
    stage_ = rest.stage;
    drop(writer_, ports_, stage_);
}

}  // namespace recovery
