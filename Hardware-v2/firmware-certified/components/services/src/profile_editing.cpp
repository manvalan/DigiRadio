// uses-cert: stamp-file GOLD 032A-3A80-343F-5E9E
/// @file
/// Changes to the profile of the source in use.

#include "svc/profile_editing.hpp"

namespace svc {

namespace {

/// What a failure of the sink is to who asked for the change.
// uses-cert: stamp GOLD 8641-04D5-E6EE-5298
ProfileEditError editErrorOf(SinkError error)
{
    switch (error) {
    case SinkError::AnalogOff:
        return ProfileEditError::AnalogOff;
    case SinkError::NotReady:
        return ProfileEditError::NotReady;
    case SinkError::Timeout:
        return ProfileEditError::Timeout;
    case SinkError::Rejected:
        return ProfileEditError::Rejected;
    case SinkError::Failed:
        break;
    }
    return ProfileEditError::Failed;
}

}  // namespace

// uses-cert: stamp GOLD 2E4D-AC65-F710-D95D
ProfileEditing::ProfileEditing(ProfileBook& book, ISoundProfileSink& sink,
                               ISourceHold& source, const IMillisClock& clock)
    : book_(book), sink_(sink), source_(source), clock_(clock)
{
}

// uses-cert: stamp GOLD 354D-1D78-699E-3046
ActiveProfile ProfileEditing::read() const
{
    const SourceHold held = source_.hold();
    // The last radio band always has a profile.
    const ProfiledSource source = profiledSource(held.current)
                                      .value_or(*profiledSource(
                                          held.lastRadio));
    return {source, book_.profileOf(source)};
}

// uses-cert: stamp GOLD 0107-FC26-0A4B-6E49
std::expected<void, ProfileEditError> ProfileEditing::change(
    const ProfilePatch& patch)
{
    if (!book_.writable()) {
        return std::unexpected(ProfileEditError::ReadOnly);
    }
    const SourceHold held = source_.hold();
    const auto source = profiledSource(held.current);
    if (!source) {
        return std::unexpected(ProfileEditError::NoProfile);
    }
    return changeHeld(*source, patch);
}

// uses-cert: stamp GOLD E669-07DE-7428-1A4E
std::expected<void, ProfileEditError> ProfileEditing::changeHeld(
    ProfiledSource source, const ProfilePatch& patch)
{
    const core::SoundProfile old = book_.profileOf(source);
    const auto next = patched(old, patch);
    if (!next) {
        return std::unexpected(ProfileEditError::LockedStage);
    }
    if (*next == old) {
        return {};
    }
    return writeThrough(source, old, *next);
}

// uses-cert: stamp GOLD 4489-A1A5-C34C-1E6D
std::expected<void, ProfileEditError> ProfileEditing::writeThrough(
    ProfiledSource source, const core::SoundProfile& old,
    const core::SoundProfile& next)
{
    if (const auto applied = sink_.apply(source, next); !applied) {
        // The DSP may have taken part of the new one. The error reported is
        // the first; a failed write back is healed by the next apply.
        static_cast<void>(sink_.apply(source, old));
        return std::unexpected(editErrorOf(applied.error()));
    }
    if (!book_.put(source, next, clock_.now())) {
        return std::unexpected(ProfileEditError::ReadOnly);
    }
    return {};
}

}  // namespace svc
