// uses-cert: stamp-file GOLD 4207-1F88-CA4B-56AB
/// @file
/// One visit of the installer.

#include "recovery_shell/recovery_job.hpp"

#include <utility>

#include "recovery_shell/recovery_shell_constants.hpp"

namespace recovery_shell {

namespace {

/// True where the installer is in the middle of an installation.
// uses-cert: stamp GOLD 9E92-3655-2F7B-BBDE
bool isBusy(recovery::InstallStage stage) noexcept
{
    return stage != recovery::InstallStage::Idle &&
           stage != recovery::InstallStage::Done &&
           stage != recovery::InstallStage::Retrying &&
           stage != recovery::InstallStage::Failed;
}

/// True from the last check of the conditions on: the flash may be touched.
// uses-cert: stamp GOLD 4E6A-6B7D-6710-EE78
bool mayWrite(recovery::InstallStage stage) noexcept
{
    return isBusy(stage) && stage != recovery::InstallStage::Fetching;
}

}  // namespace

// uses-cert: stamp GOLD F131-4919-C9A1-D7EA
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
// uses-cert: stamp GOLD 0ED0-64C1-440A-8434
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

// uses-cert: stamp GOLD E9C5-6434-656A-5AE8
bool RecoveryJob::settled() const
{
    const recovery::InstallStage stage = installer_->stage();
    return stage == recovery::InstallStage::Done ||
           stage == recovery::InstallStage::Failed;
}

// uses-cert: stamp GOLD 702E-6CEA-25CA-E9BF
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
// uses-cert: stamp GOLD 51C1-0113-7847-0A78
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
// uses-cert: stamp GOLD F49A-B66A-7434-FF19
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
// uses-cert: stamp GOLD 4251-0BF5-F72F-6D4D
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

// uses-cert: stamp GOLD 8394-54A5-57F9-B3C8
void RecoveryJob::publish()
{
    parts_.observer.onInstall(
        {installer_ ? installer_->stage() : recovery::InstallStage::Idle,
         last_, slot_});
}

}  // namespace recovery_shell
