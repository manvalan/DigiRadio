// uses-cert: stamp-file GOLD D983-8276-89C5-168B
/// @file
/// Read the ID again, or publish the failure of the volume.
#include "diag_board/u3_watch.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

// uses-cert: stamp GOLD AF08-9F83-8818-16C8
void U3Watch::booted(const storage::U3Look& look, core::Instant<core::ms> at)
{
    if (look.idle) {
        flash_.noteIdleSample(*look.idle);
    }
    flash_.onIdentify(look.outcome, look.identity, at);
    if (flash_.read().outcome == Outcome::Passed) {
        passed_.emplace(look);
        last_ = Published{Health::Sound, at};
    }
}

// uses-cert: stamp GOLD 9CFF-8D63-6867-4B28
void U3Watch::tick(core::Instant<core::ms> now)
{
    if (!passed_) {
        return;
    }
    const Health health = volumeHealth();
    if (health == Health::Unknown) {
        return;
    }
    if (health == last_->health && now - last_->at < kIdentityRefresh) {
        return;
    }
    publish({health, now});
}

// uses-cert: stamp GOLD 85FA-4833-DBCD-A43F
U3Watch::Health U3Watch::volumeHealth() const noexcept
{
    return files_ != nullptr ? healthOf(files_->snapshot()) : Health::Sound;
}

// uses-cert: stamp GOLD 992F-B7DC-3A58-BE53
U3Watch::Health U3Watch::healthOf(
    const storage::FsSnapshot& snapshot) noexcept
{
    if (snapshot.io == storage::VolumeIo::Failed) {
        return Health::Io;
    }
    if (snapshot.state == storage::FsState::Unavailable) {
        return Health::Unavailable;
    }
    if (snapshot.state == storage::FsState::Formatting) {
        return Health::Formatting;
    }
    if (snapshot.state != storage::FsState::Mounted) {
        return Health::Unknown;
    }
    return snapshot.usage ? Health::Sound : Health::Io;
}

// uses-cert: stamp GOLD C3E3-8C41-2317-204F
void U3Watch::publish(const Published& next)
{
    if (next.health == Health::Sound) {
        reread(next.at);
        return;
    }
    last_ = next;
    if (next.health == Health::Formatting) {
        flash_.onFormatting(next.at);
        return;
    }
    flash_.onVolumeFault(next.health == Health::Io ? VolumeFault::Io
                                                   : VolumeFault::Unavailable,
                         next.at);
}

// uses-cert: stamp GOLD 2871-C422-5C78-1193
void U3Watch::reread(core::Instant<core::ms> at)
{
    const auto id = identity_.readId();
    if (!id && id.error() == platform::PlatformError::Busy) {
        return;
    }
    last_ = Published{Health::Sound, at};
    if (!id) {
        flash_.onRereadFault(RereadFault::ReadFailed, at);
    } else if (*id != passed_->identity.readId) {
        flash_.onRereadFault(RereadFault::Changed, at);
        // Latched: nothing later may turn this boot good again.
        passed_.reset();
    } else {
        flash_.onIdentify(passed_->outcome, passed_->identity, at);
    }
}

}  // namespace diag
