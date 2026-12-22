// uses-cert: stamp-file GOLD BA8F-7562-5A68-EB31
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
// uses-cert: stamp GOLD A85F-F207-2A22-C752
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
};

/// Reads and changes the profile of the source in use.
// uses-cert: stamp GOLD DCD6-D42C-8038-67A6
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
