// uses-cert: stamp-file GOLD C742-5DAA-8AB0-1478
/// @file
/// Loading and delayed writing of the profiles.

#include "svc/profile_book.hpp"

#include <cstdint>
#include <span>
#include <vector>

#include "svc/profile_codec.hpp"
#include "svc/profile_constants.hpp"

namespace svc {

namespace {

/// What a load found, and the profiles to start from.
// uses-cert: stamp GOLD C7E1-D90B-0E39-E84E
struct Loaded {
    /// The condition.
    ProfileLoad load;
    /// The profiles; the factory ones when none could be taken.
    ProfileSet set;
};

/// What the stored bytes are.
// uses-cert: stamp GOLD 7169-8F31-174A-9DCA
Loaded takenFrom(std::span<const std::uint8_t> bytes)
{
    const auto decoded = ProfileCodec::decode(bytes);
    if (decoded) {
        return {ProfileLoad::Loaded, *decoded};
    }
    const bool newer = decoded.error() == ProfileDecodeError::UnknownVersion;
    return {newer ? ProfileLoad::UnknownVersion : ProfileLoad::Corrupt,
            ProfileSet::factory()};
}

/// Reads the profiles from the store.
// uses-cert: stamp GOLD 32E2-4124-C406-F7C2
Loaded readFrom(const IKeyValueStore& store)
{
    const auto stored = store.read(StoreKey::AudioProfiles);
    if (!stored) {
        // A value too long for the store never becomes readable by retrying.
        return {stored.error() == StoreError::TooLarge
                    ? ProfileLoad::Corrupt
                    : ProfileLoad::ReadFailed,
                ProfileSet::factory()};
    }
    if (!stored->has_value()) {
        return {ProfileLoad::Empty, ProfileSet::factory()};
    }
    return takenFrom(**stored);
}

/// The result a load reports for a condition.
// uses-cert: stamp GOLD DC40-9370-1DDA-4EE7
std::expected<void, ProfileLoadError> reportOf(ProfileLoad load)
{
    switch (load) {
    case ProfileLoad::ReadFailed:
        return std::unexpected(ProfileLoadError::ReadFailed);
    case ProfileLoad::Corrupt:
        return std::unexpected(ProfileLoadError::Corrupt);
    case ProfileLoad::UnknownVersion:
        return std::unexpected(ProfileLoadError::UnknownVersion);
    case ProfileLoad::NotLoaded:
    case ProfileLoad::Loaded:
    case ProfileLoad::Empty:
        break;
    }
    return {};
}

/// Whether a change may be written over what is stored.
// uses-cert: stamp GOLD 751A-1093-695A-6A85
bool mayBeWrittenOver(ProfileLoad load)
{
    return load == ProfileLoad::Loaded || load == ProfileLoad::Empty ||
           load == ProfileLoad::Corrupt;
}

}  // namespace

// uses-cert: stamp GOLD 1D13-760D-AF9A-4E52
ProfileBook::ProfileBook(IKeyValueStore& store)
    : store_(store), set_(ProfileSet::factory())
{
}

// uses-cert: stamp GOLD 637A-1175-FF55-9075
std::expected<void, ProfileLoadError> ProfileBook::load()
{
    const Loaded found = readFrom(store_);
    const std::lock_guard lock(mutex_);
    set_ = found.set;
    // What a corrupt blob holds is unknown: any change replaces it.
    stored_ = found.load == ProfileLoad::Corrupt
                  ? std::nullopt
                  : std::optional<ProfileSet>(found.set);
    dirtySince_.reset();
    status_.load = found.load;
    return reportOf(found.load);
}

// uses-cert: stamp GOLD 8C4E-89E6-8408-31B6
core::SoundProfile ProfileBook::profileOf(ProfiledSource source) const
{
    const std::lock_guard lock(mutex_);
    return set_.of(source);
}

// uses-cert: stamp GOLD 41EC-CAD6-953B-D916
std::expected<void, ProfileBookError> ProfileBook::put(
    ProfiledSource source, const core::SoundProfile& profile,
    core::Instant<core::ms> now)
{
    const std::lock_guard lock(mutex_);
    if (!mayBeWrittenOver(status_.load)) {
        return std::unexpected(ProfileBookError::ReadOnly);
    }
    if (set_.of(source) != profile) {
        set_ = set_.with(source, profile);
        dirtySince_ = now;
    }
    return {};
}

// uses-cert: stamp GOLD BD80-5C5A-B02A-C650
void ProfileBook::tick(core::Instant<core::ms> now)
{
    reloadIfFailed(now);
    const auto snapshot = dueSnapshot(now);
    if (!snapshot) {
        return;
    }
    if (!store_.write(StoreKey::AudioProfiles,
                      ProfileCodec::encode(*snapshot))) {
        retryLater(now);
        return;
    }
    settle(*snapshot);
}

// uses-cert: stamp GOLD 2250-ED86-B4BE-AF68
ProfileStatus ProfileBook::status() const
{
    const std::lock_guard lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 9470-9843-F100-B336
bool ProfileBook::writable() const
{
    return mayBeWrittenOver(status().load);
}

// uses-cert: stamp GOLD 0D07-91B8-FFAF-0560
void ProfileBook::reloadIfFailed(core::Instant<core::ms> now)
{
    if (status().load != ProfileLoad::ReadFailed ||
        now - attemptAt_ < kProfileReloadDelay) {
        return;
    }
    attemptAt_ = now;
    // The outcome is kept in the status, where health reads it.
    static_cast<void>(load());
}

// uses-cert: stamp GOLD 0CD9-C764-08F2-8C2C
std::optional<ProfileSet> ProfileBook::dueSnapshot(
    core::Instant<core::ms> now)
{
    const std::lock_guard lock(mutex_);
    if (!dirtySince_ || now - *dirtySince_ < kProfileWriteDelay) {
        return std::nullopt;
    }
    if (stored_ == set_) {
        dirtySince_.reset();
        return std::nullopt;
    }
    return set_;
}

// uses-cert: stamp GOLD 3DC5-0574-6892-E59C
void ProfileBook::retryLater(core::Instant<core::ms> now)
{
    const std::lock_guard lock(mutex_);
    status_.write = ProfileWrite::Failed;
    dirtySince_ = now;
}

// uses-cert: stamp GOLD 99D2-7791-4C9C-5B91
void ProfileBook::settle(const ProfileSet& written)
{
    const std::lock_guard lock(mutex_);
    status_.write = ProfileWrite::Written;
    stored_ = written;
    // A change made during the write is still to be written.
    if (set_ == written) {
        dirtySince_.reset();
    }
}

}  // namespace svc
