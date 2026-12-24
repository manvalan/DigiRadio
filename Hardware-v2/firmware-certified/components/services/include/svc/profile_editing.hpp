// uses-cert: stamp-file GOLD 5BCE-249B-9148-C907
/// @file
/// Changes to the profile of the source in use.
#pragma once

#include <expected>

#include "svc/millis_clock.hpp"
#include "svc/profile_book.hpp"
#include "svc/profile_editor_port.hpp"
#include "svc/sound_profile_sink.hpp"
#include "svc/source_hold.hpp"

namespace svc {

/// Writes a change to the DSP first and records it only when it sounds. The
/// source is held meanwhile, so the change cannot land on another one.
// uses-cert: stamp GOLD 685D-6A35-545C-3446
class ProfileEditing final : public IProfileEditor {
public:
    /// Everything given must outlive this.
    ProfileEditing(ProfileBook& book, ISoundProfileSink& sink,
                   ISourceHold& source, const IMillisClock& clock);

    /// The profile of the source in use.
    [[nodiscard]] ActiveProfile read() const override;

    /// Changes it. When the DSP refuses, the old profile is written back and
    /// nothing is recorded.
    [[nodiscard]] std::expected<void, ProfileEditError> change(
        const ProfilePatch& patch) override;

private:
    /// Applies the patch to the profile of a held source.
    [[nodiscard]] std::expected<void, ProfileEditError> changeHeld(
        ProfiledSource source, const ProfilePatch& patch);

    /// Writes the new profile to the DSP, then records it.
    [[nodiscard]] std::expected<void, ProfileEditError> writeThrough(
        ProfiledSource source, const core::SoundProfile& old,
        const core::SoundProfile& next);

    ProfileBook& book_;
    ISoundProfileSink& sink_;
    ISourceHold& source_;
    const IMillisClock& clock_;
};

}  // namespace svc
