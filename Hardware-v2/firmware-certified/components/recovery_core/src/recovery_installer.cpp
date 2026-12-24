// uses-cert: stamp-file GOLD B004-4B5F-8956-1EF8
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

/// Where the installer rests after a refusal.
// uses-cert: stamp GOLD 1521-EF0D-50E0-B408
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
// uses-cert: stamp GOLD 6987-FCD8-89F9-D8A6
bool isEnd(InstallStage stage) noexcept
{
    return stage == InstallStage::Done || stage == InstallStage::Failed;
}

/// True where nothing is under way.
// uses-cert: stamp GOLD 9273-396A-5609-3601
bool isResting(InstallStage stage) noexcept
{
    return isEnd(stage) || stage == InstallStage::Idle ||
           stage == InstallStage::Retrying;
}

/// Where the installer rests and why, once the end, if it is one, is
/// recorded.
// uses-cert: stamp GOLD 9E2B-C750-280A-8C55
struct Rest {
    /// The stage that comes next.
    InstallStage stage;
    /// Why the move stopped.
    InstallRefusal refusal;
};

/// An end that cannot be recorded is no end.
// uses-cert: stamp GOLD 59D7-7F51-5F14-C59B
Rest restAfter(InstallRefusal refusal, InstallJournal& journal)
{
    const InstallStage rest = restingStage(refusal, journal);
    if (isEnd(rest) && !journal.close(rest)) {
        return {InstallStage::Idle, InstallRefusal::Record};
    }
    return {rest, refusal};
}

/// Drops the write and the download; an end drops the old image too.
// uses-cert: stamp GOLD 6880-653F-6559-1332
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

// uses-cert: stamp GOLD 137F-1719-7FA5-B5B1
RecoveryInstaller::RecoveryInstaller(const InstallerPorts& ports,
                                     const RecoveryEntry& entry) noexcept
    : ports_(ports), entry_(&entry), journal_(ports.record, entry.fileDigest())
{
}

// uses-cert: stamp GOLD E907-1B39-584B-153F
std::expected<InstallStage, InstallRefusal> RecoveryInstaller::tick()
{
    failure_.reset();
    move();
    if (failure_) {
        return std::unexpected(*failure_);
    }
    return stage_;
}

// uses-cert: stamp GOLD D366-D52C-98A0-2EF1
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

// uses-cert: stamp GOLD 029F-AC48-A520-E327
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

// uses-cert: stamp GOLD 494E-D6A8-9000-C46D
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

// uses-cert: stamp GOLD 4AF2-0DED-3178-CE2F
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

// uses-cert: stamp GOLD 4D57-EBB9-21A4-D2E4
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
// uses-cert: stamp GOLD 8957-E6C8-E715-7E3A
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
// uses-cert: stamp GOLD 46D1-1FCD-48E2-EC2B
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

// uses-cert: stamp GOLD 82E8-E225-FFAF-155E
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

// uses-cert: stamp GOLD C8B9-CCEB-F030-FECA
void RecoveryInstaller::halt(InstallRefusal refusal)
{
    const Rest rest = restAfter(refusal, journal_);
    failure_ = rest.refusal;
    stage_ = rest.stage;
    drop(writer_, ports_, stage_);
}

}  // namespace recovery
