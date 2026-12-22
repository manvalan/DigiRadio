// uses-cert: stamp-file GOLD C120-D0BD-9CAE-8780
/// @file
/// Republish the boot verdict, or the failure of the volume.
#include "diag_board/u3_watch.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

// uses-cert: stamp GOLD 09D5-1274-CC51-797A
void U3Watch::booted(const storage::U3Look& look, core::Instant<core::ms> at)
{
    flash_.onIdentify(look.outcome, look.identity, at);
    if (flash_.read().outcome == Outcome::Passed) {
        passed_.emplace(look);
        last_ = Published{Health::Sound, at};
    }
}

// uses-cert: stamp GOLD 701C-C5DD-E3ED-A899
void U3Watch::tick(core::Instant<core::ms> now)
{
    if (!passed_) {
        return;
    }
    const Health health = healthOf(files_.snapshot());
    if (health == Health::Unknown) {
        return;
    }
    if (health == last_->health && now - last_->at < kIdentityRefresh) {
        return;
    }
    publish({health, now});
}

// uses-cert: stamp GOLD 7816-A6A8-E30A-62D9
U3Watch::Health U3Watch::healthOf(
    const storage::FsSnapshot& snapshot) noexcept
{
    if (snapshot.io == storage::VolumeIo::Failed) {
        return Health::Io;
    }
    if (snapshot.state == storage::FsState::Unavailable) {
        return Health::Unavailable;
    }
    if (snapshot.state != storage::FsState::Mounted) {
        return Health::Unknown;
    }
    return snapshot.usage ? Health::Sound : Health::Io;
}

// uses-cert: stamp GOLD 927F-C953-8184-D696
void U3Watch::publish(const Published& next)
{
    last_ = next;
    if (next.health == Health::Sound) {
        flash_.onIdentify(passed_->outcome, passed_->identity, next.at);
        return;
    }
    flash_.onVolumeFault(next.health == Health::Io ? VolumeFault::Io
                                                   : VolumeFault::Unavailable,
                         next.at);
}

}  // namespace diag
