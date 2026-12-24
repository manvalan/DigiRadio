// uses-cert: stamp-file GOLD E663-7C14-4085-1B0D
/// @file
/// One visit of the installer.

#include "recovery_shell/recovery_job.hpp"

#include <utility>

#include "recovery_shell/recovery_shell_constants.hpp"

namespace recovery_shell {

namespace {

/// True where the installer is in the middle of an installation.
// uses-cert: stamp GOLD A46B-16CD-1034-EA79
bool isBusy(recovery::InstallStage stage) noexcept
{
    return stage != recovery::InstallStage::Idle &&
           stage != recovery::InstallStage::Done &&
           stage != recovery::InstallStage::Failed;
}

/// True from the last check of the conditions on: the flash may be touched.
// uses-cert: stamp GOLD 08C3-C853-C6E9-9BB1
bool mayWrite(recovery::InstallStage stage) noexcept
{
    return isBusy(stage) && stage != recovery::InstallStage::Fetching;
}

}  // namespace

// uses-cert: stamp GOLD C0F4-A8ED-2431-BEEE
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
// uses-cert: stamp GOLD 1296-4789-438A-B3F5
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

// uses-cert: stamp GOLD D739-B373-6CE6-9DED
bool RecoveryJob::settled() const
{
    const recovery::InstallStage stage = installer_->stage();
    return stage == recovery::InstallStage::Done ||
           stage == recovery::InstallStage::Failed;
}

// uses-cert: stamp GOLD F069-5E43-01FF-EDBA
void RecoveryJob::drive()
{
    const ReleaseAtEnd released{parts_.lock};
    move();
    while (isBusy(installer_->stage())) {
        parts_.delay.wait(kRecoveryBlockPause);
        move();
    }
}

/// A stage that writes changes the slot, so it is read again afterwards.
// uses-cert: stamp GOLD 99C2-84AB-3621-FE76
void RecoveryJob::move()
{
    if (mayWrite(installer_->stage())) {
        parts_.lock.take();
        slot_.reset();
    }
    const auto made = installer_->tick();
    last_.reset();
    if (!made) {
        last_ = made.error();
    }
    publish();
}

/// Reads the slot that does not run, unless it is known.
// uses-cert: stamp GOLD 8524-9AC4-7E80-C9BD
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

// uses-cert: stamp GOLD B3CE-C7D7-C3F4-CF5A
void RecoveryJob::publish()
{
    parts_.observer.onInstall(
        {installer_ ? installer_->stage() : recovery::InstallStage::Idle,
         last_, slot_});
}

}  // namespace recovery_shell
