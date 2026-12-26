// uses-cert: stamp-file GOLD 21B3-018A-EC91-E6CB
/// @file
/// Read the ID again, or publish the failure of the volume.
#include "diag_board/u3_watch.hpp"

#include "diag_board/diag_board_constants.hpp"

namespace diag {

// uses-cert: stamp GOLD B088-C5C5-7505-C638
void U3Watch::booted(const storage::U3Look& look, core::Instant<core::ms> at)
{
    if (look.idle) {
        flash_.noteIdleSample(*look.idle);
    }
    flash_.onIdentify(look.outcome, look.identity, at);
    if (flash_.read().outcome == Outcome::Passed) {
        passed_.emplace(look);
        last_ = Published{Health::Sound, at};
        noteIdRead(at);
    }
}

// uses-cert: stamp GOLD 11F2-E3A3-B92A-0C4B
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

// uses-cert: stamp GOLD 3725-7E6F-EF2D-92D4
U3Watch::Health U3Watch::volumeHealth() const noexcept
{
    return files_ != nullptr ? healthOf(files_->snapshot()) : Health::Sound;
}

// uses-cert: stamp GOLD EE21-6243-E876-B872
U3Watch::Health U3Watch::healthOf(
    const storage::FsSnapshot& snapshot) noexcept
{
    if (snapshot.io == storage::VolumeIo::Failed) {
        return Health::Io;
    }
    if (snapshot.state == storage::FsState::Unavailable) {
        return unavailableHealth(snapshot.diag);
    }
    if (snapshot.state == storage::FsState::TaskFailed) {
        // Nothing mounts without the fs task: a declared fault, whatever
        // the chip answers.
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

// uses-cert: stamp GOLD 3C72-08FC-E8E9-ED68
U3Watch::Health U3Watch::unavailableHealth(
    const storage::FsDiag& diag) noexcept
{
    // A known part whose volume waits for a format is a sound chip: the trial
    // goes on with the internal copy of the images, and its ID is still read
    // again, so another ID still fails it.
    return storage::waitsForFormat(diag.reason) ? Health::Sound
                                                : Health::Unavailable;
}

// uses-cert: stamp GOLD 77B6-C4CD-8E94-B0FF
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

// uses-cert: stamp GOLD FA2C-B629-52F1-7248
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
        noteIdRead(at);
    }
}

// uses-cert: stamp GOLD 4B59-A833-83F0-320F
std::optional<core::Instant<core::ms>> U3Watch::lastIdAt() const noexcept
{
    const std::int64_t ms = idReadMs_.load();
    if (ms == kNoIdRead) {
        return std::nullopt;
    }
    return core::Instant<core::ms>{core::Delay<core::ms>{ms}};
}

// uses-cert: stamp GOLD 1E1E-529A-5511-4639
void U3Watch::noteIdRead(core::Instant<core::ms> at) noexcept
{
    idReadMs_.store(at.fromOrigin().value());
}

}  // namespace diag
