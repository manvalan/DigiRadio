// uses-cert: stamp-file GOLD C5D3-DEE1-1295-CE93
/// @file
/// One visit of the installer.

#include "recovery_shell/recovery_job.hpp"

#include <utility>

#include "recovery_shell/recovery_shell_constants.hpp"

namespace recovery_shell {

namespace {

/// True where the installer is in the middle of an installation.
// uses-cert: stamp GOLD F43E-E820-A992-6592
bool isBusy(recovery::InstallStage stage) noexcept
{
    return stage != recovery::InstallStage::Idle &&
           stage != recovery::InstallStage::Done &&
           stage != recovery::InstallStage::Retrying &&
           stage != recovery::InstallStage::Failed;
}

/// True from the last check of the conditions on: the flash may be touched.
// uses-cert: stamp GOLD 08C3-C853-C6E9-9BB1
bool mayWrite(recovery::InstallStage stage) noexcept
{
    return isBusy(stage) && stage != recovery::InstallStage::Fetching;
}

}  // namespace

// uses-cert: stamp GOLD E0F8-602E-710E-BAE5
void RecoveryJob::run()
{
    if (auto offer = parts_.offer.read()) {
        adopt(std::move(*offer));
        if (!settled()) {
            drive();
        }
    }
    survey();
    publish();
}

/// The entry is replaced in place, so the installer of the same file keeps
/// the wait after a failed download.
// uses-cert: stamp GOLD 4993-A064-280C-08B2
void RecoveryJob::adopt(recovery::RecoveryEntry offer)
{
    if (entry_ && entry_->fileDigest() != offer.fileDigest()) {
        installer_.reset();
    }
    entry_ = std::move(offer);
    if (!installer_) {
        installer_.emplace(parts_.ports, *entry_);
    }
}

// uses-cert: stamp GOLD FE28-B120-CD4F-C0AD
bool RecoveryJob::settled() const
{
    const recovery::InstallStage stage = installer_->stage();
    return stage == recovery::InstallStage::Done ||
           stage == recovery::InstallStage::Failed;
}

// uses-cert: stamp GOLD 2536-8CA4-610E-46F8
void RecoveryJob::drive()
{
    const ReleaseAtEnd released{parts_.lock};
    move();
    while (isBusy(installer_->stage())) {
        parts_.delay.wait(kRecoveryBlockPause);
        move();
    }
}

/// The lock is taken before every move that may change the flash: all but
/// the download, since opening may erase a slot left by a try that did not
/// end. It is kept only from the last check of the conditions on.
// uses-cert: stamp GOLD 3286-8038-F4BC-2327
void RecoveryJob::move()
{
    const recovery::InstallStage from = installer_->stage();
    if (from != recovery::InstallStage::Fetching) {
        parts_.lock.take();
    }
    const auto made = installer_->tick();
    if (!mayWrite(installer_->stage())) {
        parts_.lock.release();
    }
    note(made);
    if (mayWrite(from)) {
        slot_.reset();
    }
    publish();
}

/// Keeps why the move stopped. A flash error or a last try may have left
/// the slot empty, so it is read again.
// uses-cert: stamp GOLD 3B4E-3959-7222-CB0B
void RecoveryJob::note(const Move& made)
{
    last_.reset();
    if (made) {
        return;
    }
    last_ = made.error();
    if (made.error() == recovery::InstallRefusal::Flash ||
        made.error() == recovery::InstallRefusal::AttemptsExhausted) {
        slot_.reset();
    }
}

/// Reads the slot that does not run, unless it is known.
// uses-cert: stamp GOLD F6D6-F5BA-9672-E0D2
void RecoveryJob::survey()
{
    if (slot_) {
        return;
    }
    boot::ISlotTable& slots = parts_.ports.slots;
    const boot::SlotNumber first{0};
    const auto other = slots.describe(
        slots.runningIndex() == first ? boot::SlotNumber{1} : first);
    if (other) {
        slot_ = other->content();
    }
}

// uses-cert: stamp GOLD 7C1D-2C72-590E-7B73
void RecoveryJob::publish()
{
    parts_.observer.onInstall(
        {installer_ ? installer_->stage() : recovery::InstallStage::Idle,
         last_, slot_});
}

}  // namespace recovery_shell
