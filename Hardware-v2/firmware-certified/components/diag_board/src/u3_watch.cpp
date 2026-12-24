// uses-cert: stamp-file GOLD 0E79-1A5F-7952-7EA1
/// @file
/// Read the ID again, or publish the failure of the volume.
#include "diag_board/u3_watch.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

// uses-cert: stamp GOLD 98F4-6E3B-63B1-2065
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

// uses-cert: stamp GOLD ABB3-0CB9-3D0F-0D19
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

// uses-cert: stamp GOLD 1248-74FA-85ED-C4F4
U3Watch::Health U3Watch::volumeHealth() const noexcept
{
    return files_ != nullptr ? healthOf(files_->snapshot()) : Health::Sound;
}

// uses-cert: stamp GOLD 55A0-5B77-B1AC-F486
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

// uses-cert: stamp GOLD 2B64-624F-DE76-8282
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

// uses-cert: stamp GOLD 7218-C035-B93C-25C2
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
