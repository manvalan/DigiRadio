// uses-cert: stamp-file GOLD 59DC-CBE6-048A-F39F
/// @file
/// Port through which the rest of the radio reads and changes the sound of
/// the source in use.
#pragma once

#include <cstdint>
#include <expected>

#include "core/sound_profile.hpp"
#include "svc/profile_patch.hpp"
#include "svc/profiled_source.hpp"

namespace svc {

/// A profile and the source it belongs to, read together.
// uses-cert: stamp GOLD 870D-822D-12CA-DEE5
struct ActiveProfile {
    /// The source.
    ProfiledSource source;
    /// Its profile.
    core::SoundProfile profile;
};

/// Why a change was refused.
enum class ProfileEditError : std::uint8_t {
    /// The stored profiles cannot be written.
    ReadOnly,
    /// The first stage of the equalizer is fixed.
    LockedStage,
    /// The source in use has no profile.
    NoProfile,
    AnalogOff,
    NotReady,
    Timeout,
    Failed,
    Rejected,
    /// The sound is held: nothing was written; ask again later.
    Held,
};

/// Reads and changes the profile of the source in use.
// uses-cert: stamp GOLD 67D6-670C-6AA7-1EEB
class IProfileEditor {
public:
    /// Lets the concrete editor release its resources.
    virtual ~IProfileEditor() = default;

    /// The profile of the source in use; of the last radio band while the
    /// source has none.
    [[nodiscard]] virtual ActiveProfile read() const = 0;

    /// Makes the change sound and records it, or neither.
    [[nodiscard]] virtual std::expected<void, ProfileEditError> change(
        const ProfilePatch& patch) = 0;
};

}  // namespace svc
