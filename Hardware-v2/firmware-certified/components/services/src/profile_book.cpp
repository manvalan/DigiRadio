// uses-cert: stamp-file GOLD C215-49D0-1D45-C271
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
// uses-cert: stamp GOLD B743-AAF3-154E-8C05
struct Loaded {
    /// The condition.
    ProfileLoad load;
    /// The profiles; the factory ones when none could be taken.
    ProfileSet set;
};

/// What the stored bytes are.
// uses-cert: stamp GOLD B47D-B2E3-AB6A-3BAF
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
// uses-cert: stamp GOLD 501C-BE4C-587B-FDE6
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
// uses-cert: stamp GOLD EA18-33E3-6405-B1E5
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
// uses-cert: stamp GOLD 4DEB-4976-0002-3B10
bool mayBeWrittenOver(ProfileLoad load)
{
    return load == ProfileLoad::Loaded || load == ProfileLoad::Empty ||
           load == ProfileLoad::Corrupt;
}

}  // namespace

// uses-cert: stamp GOLD F895-57DD-6237-170B
ProfileBook::ProfileBook(IKeyValueStore& store)
    : store_(store), set_(ProfileSet::factory())
{
}

// uses-cert: stamp GOLD AC05-6141-7DB6-35DB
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

// uses-cert: stamp GOLD 375F-1911-DA8F-6205
core::SoundProfile ProfileBook::profileOf(ProfiledSource source) const
{
    const std::lock_guard lock(mutex_);
    return set_.of(source);
}

// uses-cert: stamp GOLD 3359-FE81-6DDB-3132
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

// uses-cert: stamp GOLD 929A-77A5-3610-0E24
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

// uses-cert: stamp GOLD 6D41-600A-D494-4ECC
ProfileStatus ProfileBook::status() const
{
    const std::lock_guard lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD B839-5939-C380-2A8B
bool ProfileBook::writable() const
{
    return mayBeWrittenOver(status().load);
}

// uses-cert: stamp GOLD B35D-B7BE-81BC-7B88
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

// uses-cert: stamp GOLD 3689-649D-328D-4B53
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

// uses-cert: stamp GOLD 82D8-6301-BC75-3642
void ProfileBook::retryLater(core::Instant<core::ms> now)
{
    const std::lock_guard lock(mutex_);
    status_.write = ProfileWrite::Failed;
    dirtySince_ = now;
}

// uses-cert: stamp GOLD DDA6-D90F-D057-E2F9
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
