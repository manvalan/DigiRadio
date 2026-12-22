// uses-cert: stamp-file GOLD B3E1-411A-0BF6-81A9
/// @file
/// The profiles in RAM, written to storage only after a quiet time.
#pragma once

#include <expected>
#include <mutex>
#include <optional>

#include "core/point.hpp"
#include "core/sound_profile.hpp"
#include "svc/key_value_store.hpp"
#include "svc/profile_set.hpp"
#include "svc/profile_status.hpp"
#include "svc/profiled_source.hpp"

namespace svc {

/// Keeps the profiles without wearing the flash. Any task may call it; one
/// task alone ticks it. The store is used outside the lock.
// uses-cert: stamp GOLD 2081-314B-A3C6-6838
class ProfileBook {
public:
    /// Factory profiles, not writable until a load. The store must outlive
    /// the book.
    explicit ProfileBook(IKeyValueStore& store);

    /// Takes the stored profiles. Saved bytes that could not be read, or of
    /// a newer version, are never written over; corrupt ones are replaced by
    /// the next change. Never writes.
    [[nodiscard]] std::expected<void, ProfileLoadError> load();

    /// The profile of the source.
    [[nodiscard]] core::SoundProfile profileOf(ProfiledSource source) const;

    /// Takes the profile at once; it is written later.
    [[nodiscard]] std::expected<void, ProfileBookError> put(
        ProfiledSource source, const core::SoundProfile& profile,
        core::Instant<core::ms> now);

    /// Writes a change quiet for long enough, and reads again after a failed
    /// read. A failed write is tried again after the delay.
    void tick(core::Instant<core::ms> now);

    /// The last load and the last write.
    [[nodiscard]] ProfileStatus status() const;

    /// Whether a change can be recorded.
    [[nodiscard]] bool writable() const;

private:
    /// Loads again when the last read failed and the delay has passed.
    void reloadIfFailed(core::Instant<core::ms> now);

    /// The profiles to write at this instant, if any.
    [[nodiscard]] std::optional<ProfileSet> dueSnapshot(
        core::Instant<core::ms> now);

    /// Records a failed write, to be tried again after the delay.
    void retryLater(core::Instant<core::ms> now);

    /// Records that the snapshot is what is stored now.
    void settle(const ProfileSet& written);

    IKeyValueStore& store_;
    ProfileSet set_;
    std::optional<ProfileSet> stored_;
    std::optional<core::Instant<core::ms>> dirtySince_;
    core::Instant<core::ms> attemptAt_{core::Delay<core::ms>{0}};
    ProfileStatus status_;
    mutable std::mutex mutex_;
};

}  // namespace svc
