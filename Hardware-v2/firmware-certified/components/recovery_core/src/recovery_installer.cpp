// uses-cert: stamp-file GOLD 55F9-F0B9-6D37-CAED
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

/// The stage after the download; a failed or wrong one is not tried again
/// for a while.
// uses-cert: stamp GOLD 0B2D-7F49-DD62-BD72
std::expected<InstallStage, InstallRefusal> fetched(
    const InstallerPorts& ports, const RecoveryEntry& entry,
    InstallTimer& timer)
{
    const auto checked = download(ports, entry);
    if (!checked) {
        timer.retryAfter(kFetchRetry);
        return std::unexpected(checked.error());
    }
    return InstallStage::Verified;
}

/// The stage after the end is recorded.
// uses-cert: stamp GOLD B9A9-973B-9DEC-55FD
std::expected<InstallStage, InstallRefusal> recorded(InstallJournal& journal)
{
    return journal.close(InstallStage::Done).transform([] {
        return InstallStage::Done;
    });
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

/// True for the moves the deadline may stop. A slot that read back right is
/// only left to record.
// uses-cert: stamp GOLD 6B85-72F8-AFA1-A233
bool isTimed(InstallStage stage) noexcept
{
    return !isResting(stage) && stage != InstallStage::Recording;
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

/// Drops the write and the download and gives the slot back; an end drops
/// the old image too.
// uses-cert: stamp GOLD D343-5C1A-907A-8A71
void drop(std::optional<SlotImageWriter>& writer, const InstallerPorts& ports,
          InstallStage stage)
{
    writer.reset();
    ports.source.discard();
    ports.target.arbiter.release(boot::SafeSlotUse::Rewrite);
    if (isEnd(stage)) {
        ports.target.backup.discard();
    }
}

}  // namespace

// uses-cert: stamp GOLD FC63-6FE6-4369-0665
RecoveryInstaller::RecoveryInstaller(const InstallerPorts& ports,
                                     const RecoveryEntry& entry) noexcept
    : ports_(ports), entry_(&entry), journal_(ports.record, entry.fileDigest()),
      timer_(ports.clock)
{
}

// uses-cert: stamp GOLD E982-397A-A183-DA72
std::expected<InstallStage, InstallRefusal> RecoveryInstaller::tick()
{
    refusals_.move.reset();
    if (isTimed(stage_) && timer_.expired()) {
        interrupt();
    } else {
        move();
    }
    if (refusals_.move) {
        return std::unexpected(*refusals_.move);
    }
    return stage_;
}

// uses-cert: stamp GOLD B9B7-9281-3194-931E
void RecoveryInstaller::move()
{
    if (isResting(stage_)) {
        open();
        return;
    }
    switch (stage_) {
    case InstallStage::Fetching:
        settle(fetched(ports_, *entry_, timer_));
        break;
    case InstallStage::Verified:
        commit();
        break;
    case InstallStage::Recording:
        settle(recorded(journal_));
        break;
    case InstallStage::Restoring:
        restore();
        break;
    default:
        write();
        break;
    }
}

// uses-cert: stamp GOLD 9237-AA3E-15CD-D959
void RecoveryInstaller::open()
{
    if (timer_.waiting()) {
        halt(InstallRefusal::RetryLater);
        return;
    }
    const auto passed = InstallGate::pass(ports_, *entry_);
    if (!passed) {
        halt(InterruptedSlot::judge(ports_, *entry_, journal_,
                                    passed.error()));
        return;
    }
    timer_.start();
    stage_ = InstallStage::Fetching;
}

// uses-cert: stamp GOLD 973E-B662-2CFB-41C5
void RecoveryInstaller::commit()
{
    const auto counted =
        InstallGate::pass(ports_, *entry_)
            .and_then([this] {
                return SlotPreservation::preserve(ports_, journal_);
            })
            .and_then([this](const std::optional<OldImage>& old) {
                return InstallGate::reserve(ports_).and_then(
                    [this, &old] { return journal_.spendOne(old); });
            });
    if (!counted) {
        if (counted.error() == InstallRefusal::Backup) {
            timer_.retryAfter(kFetchRetry);
        }
        halt(counted.error());
        return;
    }
    writer_.emplace(ports_.target.flash,
                    SlotImage{ports_.source.image(), entry_->fileDigest()});
    stage_ = InstallStage::Erasing;
}

// uses-cert: stamp GOLD 477B-EA4B-29D4-A4E1
void RecoveryInstaller::write()
{
    const auto moved = markedBeforeErase(journal_, stage_).and_then([this] {
        return writer_->step();
    });
    if (!moved) {
        refusals_.restored = InstallRefusal::AttemptsExhausted;
        abandon(moved.error());
        return;
    }
    stage_ = *moved == InstallStage::Done ? InstallStage::Recording : *moved;
}

/// A failed write of a touched slot waits. After the last try, the old image
/// goes back first, if this start still has it.
// uses-cert: stamp GOLD CA2C-FCA3-D49B-033A
void RecoveryInstaller::abandon(InstallRefusal refusal)
{
    if (!journal_.touched()) {
        halt(refusal);
        return;
    }
    timer_.retryAfter(kTouchedRetry);
    const auto old = ports_.target.backup.kept();
    if (!journal_.exhausted() || !old) {
        halt(refusal);
        return;
    }
    writer_.emplace(ports_.target.flash, *old);
    timer_.start();
    stage_ = InstallStage::Restoring;
}

/// The old image read back: the slot is intact and the tries are over. The
/// end is that of exhausted tries, told with what spent the last one.
// uses-cert: stamp GOLD 26ED-D5A1-0BB8-D9DC
void RecoveryInstaller::restore()
{
    const auto moved = writer_->step();
    if (!moved) {
        halt(moved.error());
        return;
    }
    if (*moved == InstallStage::Done) {
        halt(InstallRefusal::AttemptsExhausted);
        if (refusals_.move == InstallRefusal::AttemptsExhausted) {
            refusals_.move = refusals_.restored;
        }
    }
}

// uses-cert: stamp GOLD 5BB9-A44F-B3D4-3E3C
void RecoveryInstaller::halt(InstallRefusal refusal)
{
    const Rest rest = restAfter(refusal, journal_);
    refusals_.move = rest.refusal;
    stage_ = rest.stage;
    drop(writer_, ports_, stage_);
}

/// Goes on to the stage a move reached, or rests after its refusal.
// uses-cert: stamp GOLD A5CF-0BC7-1609-74EA
void RecoveryInstaller::settle(
    const std::expected<InstallStage, InstallRefusal>& moved)
{
    if (!moved) {
        halt(moved.error());
        return;
    }
    stage_ = *moved;
    if (isEnd(stage_)) {
        drop(writer_, ports_, stage_);
    }
}

/// Time is up: what was under way ends as if its move had failed. A restore
/// cut short is not started again here; the next try comes after the wait.
// uses-cert: stamp GOLD A925-77CE-8B29-45A0
void RecoveryInstaller::interrupt()
{
    if (!writer_) {
        timer_.retryAfter(kFetchRetry);
        halt(InstallRefusal::Deadline);
        return;
    }
    writer_->unseal();
    if (stage_ == InstallStage::Restoring) {
        halt(InstallRefusal::Deadline);
        return;
    }
    refusals_.restored = InstallRefusal::Deadline;
    abandon(InstallRefusal::Deadline);
}

}  // namespace recovery
